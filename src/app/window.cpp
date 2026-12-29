// Copyright (c) 2026 Tiny Moosh Games Inc.
#define SDL_MAIN_HANDLED
#include "app/window.h"

#include <SDL.h>

#include <atomic>
#include <filesystem>
#include <optional>
#include <cstdio>
#include <vector>

#include "app/keymap.h"
#include "app/tone.h"
#include "gfx/png.h"
#include "gfx/shell_view.h"
#include "gfx/view.h"

namespace frontend {

namespace {

constexpr double kFrameSeconds = 1.0 / 60.0;
constexpr double kMaxCatchUpSeconds = 0.25;  // after a stall, don't race to catch up

// Plays the square wave on SDL's audio thread while `on` is set.
class Beeper {
public:
    ~Beeper() {
        if (device_ != 0) SDL_CloseAudioDevice(device_);
    }

    bool open() {
        SDL_AudioSpec want{};
        want.freq = 44100;
        want.format = AUDIO_S16SYS;
        want.channels = 1;
        want.samples = 256;  // ~6 ms: the beep starts and stops close to the sound timer
        want.callback = &Beeper::callback;
        want.userdata = this;
        SDL_AudioSpec have{};
        device_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);  // SDL converts if the device differs
        if (device_ == 0) return false;
        wave_ = SquareWave(have.freq);
        SDL_PauseAudioDevice(device_, 0);
        return true;
    }

    void set(bool on) { on_.store(on); }

private:
    static void SDLCALL callback(void* userdata, Uint8* stream, int length) {
        auto* self = static_cast<Beeper*>(userdata);
        self->wave_.fill(reinterpret_cast<std::int16_t*>(stream), length / 2, self->on_.load());
    }

    SDL_AudioDeviceID device_ = 0;
    SquareWave wave_{44100};
    std::atomic<bool> on_{false};
};

// SDL objects, released in reverse order.
struct Sdl {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    ~Sdl() {
        if (texture) SDL_DestroyTexture(texture);
        if (renderer) SDL_DestroyRenderer(renderer);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
    }
};

bool saveScreenshot(SDL_Renderer* renderer, const std::string& path) {
    int w = 0, h = 0;
    SDL_GetRendererOutputSize(renderer, &w, &h);
    gfx::Image image(w, h);
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGB888, image.pixels.data(), w * 4) != 0) {
        std::fprintf(stderr, "error: cannot read the window's pixels: %s\n", SDL_GetError());
        return false;
    }
    for (auto& p : image.pixels) p &= 0xFFFFFF;
    if (!gfx::writePng(path, image)) {
        std::fprintf(stderr, "error: cannot write %s\n", path.c_str());
        return false;
    }
    std::printf("saved the window's picture (%dx%d) to %s\n", w, h, path.c_str());
    return true;
}

// Debugger keys; returns false for keys that aren't one of them.
bool debuggerKey(SDL_Scancode key, chip8::Chip8& machine, chip8::Debugger& debugger) {
    switch (key) {
        case SDL_SCANCODE_SPACE:
        case SDL_SCANCODE_F5: debugger.togglePause(); return true;
        case SDL_SCANCODE_N:
        case SDL_SCANCODE_F10: debugger.pause(); debugger.step(); return true;
        case SDL_SCANCODE_M:
        case SDL_SCANCODE_F11: debugger.pause(); debugger.stepFrame(); return true;
        case SDL_SCANCODE_F9: debugger.toggleBreakpoint(machine.pc); return true;
        default: return false;
    }
}

void reportStart(const TickResult& result, const Session& session) {
    if (result.started) std::printf("started %s (%s)\n", session.name().c_str(), chip8::describe(session.settings()).c_str());
    if (!result.error.empty()) std::fprintf(stderr, "cannot start that game: %s\n", result.error.c_str());
}

// Keys for the session: reset, the picker, and the picker's own keys.
// Returns true if something new was loaded (or reset).
bool sessionKey(SDL_Scancode key, Session& session, bool& handled) {
    handled = true;
    Picker* picker = session.picker();
    switch (key) {
        case SDL_SCANCODE_F2: session.reset(); return !session.inPicker();
        case SDL_SCANCODE_F3: return session.reopenPicker();
        case SDL_SCANCODE_UP:
            if (picker) picker->move(-1);
            return false;
        case SDL_SCANCODE_DOWN:
            if (picker) picker->move(1);
            return false;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER: {
            if (!picker) return false;
            const TickResult result = session.chooseSelected();
            reportStart(result, session);
            return result.started;
        }
        default: handled = false; return false;
    }
}

// A file or folder dropped on the window: a ROM starts, a folder opens the picker.
bool loadDropped(const char* file, Session& session) {
    const std::filesystem::path path(std::u8string(reinterpret_cast<const char8_t*>(file)));  // SDL gives UTF-8
    std::string error;
    std::error_code ec;
    const bool ok = std::filesystem::is_directory(path, ec) ? session.openPicker(path, error) : session.startRom(path, error);
    if (ok) {
        std::printf("loaded %s\n", path.string().c_str());
    } else {
        std::fprintf(stderr, "cannot load %s: %s\n", path.string().c_str(), error.c_str());
    }
    return ok;
}

}  // namespace

int runWindow(Session& session, chip8::InputPlayer& input, const WindowOptions& options) {
    chip8::Chip8& machine = session.machine();
    chip8::Debugger& debugger = session.debugger();
    SDL_SetMainReady();
    Sdl sdl;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "error: cannot start SDL: %s\n", SDL_GetError());
        return 1;
    }

    Beeper beeper;
    if (!options.mute) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0 || !beeper.open()) {
            std::fprintf(stderr, "warning: no sound: %s\n", SDL_GetError());
        }
    }

    // The view's size doesn't change while it runs, so the first picture sets the window's size.
    const gfx::Image first = gfx::renderView(options.view, machine, options.scale, nullptr, &debugger);  // pickers are the same size
    const int width = first.width;
    const int height = first.height;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");  // keep pixels sharp when the window is resized
    sdl.window = SDL_CreateWindow(options.title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height,
                                  SDL_WINDOW_RESIZABLE);
    if (!sdl.window) {
        std::fprintf(stderr, "error: cannot open a window: %s\n", SDL_GetError());
        return 1;
    }
    sdl.renderer = SDL_CreateRenderer(sdl.window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!sdl.renderer) sdl.renderer = SDL_CreateRenderer(sdl.window, -1, 0);
    if (!sdl.renderer) {
        std::fprintf(stderr, "error: cannot draw in the window: %s\n", SDL_GetError());
        return 1;
    }
    SDL_RenderSetLogicalSize(sdl.renderer, width, height);  // letterbox, keep the view's shape
    sdl.texture = SDL_CreateTexture(sdl.renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, width, height);
    if (!sdl.texture) {
        std::fprintf(stderr, "error: cannot create the screen texture: %s\n", SDL_GetError());
        return 1;
    }

    const double counterHz = static_cast<double>(SDL_GetPerformanceFrequency());
    const Uint64 start = SDL_GetPerformanceCounter();
    Uint64 last = start;
    double pending = 0.0;  // emulated time owed, in seconds
    int frame = 0;
    int exitCode = 0;
    bool running = true;
    bool halted = false;
    chip8::Chip8 previous = machine;  // as it was before the instructions last shown ran
    std::string shownTitle;             // what the title bar says now
    const gfx::ShellLayout shell = gfx::shellLayout(options.scale);
    int mouseKey = -1;                  // the shell key held down with the mouse

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_DROPFILE) {
                if (loadDropped(event.drop.file, session)) {
                    halted = false;
                    previous = machine;
                }
                SDL_free(event.drop.file);
            }
            // Clicking a key on the handheld holds it down until the button is let go. The
            // renderer's logical size means the mouse position is already in picture pixels.
            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT &&
                gfx::hasShell(options.view)) {
                mouseKey = gfx::shellKeyAt(shell, event.button.x, event.button.y);
                if (mouseKey >= 0) machine.setKey(mouseKey, true);
            }
            if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT && mouseKey >= 0) {
                machine.setKey(mouseKey, false);
                mouseKey = -1;
            }
            if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
                if (event.key.keysym.scancode == SDL_SCANCODE_ESCAPE) running = false;
                if (event.type == SDL_KEYDOWN && !event.key.repeat) {
                    bool handled = false;
                    if (sessionKey(event.key.keysym.scancode, session, handled)) {
                        halted = false;
                        previous = machine;
                    }
                    if (handled || debuggerKey(event.key.keysym.scancode, machine, debugger)) continue;
                }
                const int key = keypadKeyFor(event.key.keysym.scancode);
                if (key >= 0 && !event.key.repeat) machine.setKey(key, event.type == SDL_KEYDOWN);
            }
        }

        // Run as many 60 Hz frames as real time has passed.
        const Uint64 now = SDL_GetPerformanceCounter();
        pending += static_cast<double>(now - last) / counterHz;
        last = now;
        if (pending > kMaxCatchUpSeconds) pending = kMaxCatchUpSeconds;
        const bool limited = options.frameLimit > 0;
        const chip8::Chip8 before = machine;
        const long long executed = debugger.executed();
        while (pending >= kFrameSeconds && !halted && !(limited && frame >= options.frameLimit)) {
            pending -= kFrameSeconds;
            input.apply(frame, machine, &debugger);
            const int hits = debugger.breakHits();
            const TickResult tick = session.tick();
            reportStart(tick, session);
            const auto result = tick.step;
            if (debugger.breakHits() != hits) std::printf("frame %d: %s\n", frame, chip8::describeBreak(machine).c_str());
            ++frame;
            if (result != chip8::StepResult::Ok) {
                std::fprintf(stderr, "error: frame %d: %s, opcode %04X at %03X; stopped\n", frame - 1,
                             chip8::describe(result), machine.lastOpcode, (machine.pc - 2) & 0xFFF);
                halted = true;
                exitCode = 1;
            }
        }
        beeper.set(!halted && !debugger.paused() && machine.soundTimer > 0);
        if (debugger.executed() != executed) previous = before;  // keep the highlights until more runs
        const char* state = halted ? " - stopped" : (!session.inPicker() && debugger.paused()) ? " - paused" : "";
        const std::string title = options.title + " - " + session.name() + state;
        if (title != shownTitle) {
            shownTitle = title;
            SDL_SetWindowTitle(sdl.window, title.c_str());
        }

        // Draw the same image the PNG frames use.
        const auto picker = session.picker() ? std::optional(session.picker()->screen()) : std::nullopt;
        const gfx::Image image =
            gfx::renderView(options.view, machine, options.scale, &previous, &debugger, picker ? &*picker : nullptr);
        SDL_UpdateTexture(sdl.texture, nullptr, image.pixels.data(), image.width * 4);
        SDL_SetRenderDrawColor(sdl.renderer, 0, 0, 0, 255);
        SDL_RenderClear(sdl.renderer);
        SDL_RenderCopy(sdl.renderer, sdl.texture, nullptr, nullptr);

        const bool done = limited && (frame >= options.frameLimit || halted);
        if (done) {
            if (!options.screenshot.empty() && !saveScreenshot(sdl.renderer, options.screenshot)) exitCode = 1;
            running = false;
        }
        SDL_RenderPresent(sdl.renderer);
        if (pending < kFrameSeconds) SDL_Delay(1);  // don't spin while waiting for the next frame
    }
    beeper.set(false);
    const double seconds = static_cast<double>(SDL_GetPerformanceCounter() - start) / counterHz;
    std::printf("window closed after %d frames in %.2f s (%.1f frames/s)\n", frame, seconds,
                seconds > 0 ? frame / seconds : 0.0);
    return exitCode;
}

}  // namespace frontend
