// Copyright (c) 2026 Tiny Moosh Games Inc.
#include "asm/assembler.h"

#include <cctype>
#include <optional>
#include <stdexcept>

namespace chip8asm {

namespace {

// Thrown inside the assembler and turned into an error message with the line.
struct AsmError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

bool isIdentStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '.'; }
bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.'; }

bool isIdentifier(std::string_view s) {
    if (s.empty() || !isIdentStart(s[0])) return false;
    for (char c : s) {
        if (!isIdentChar(c)) return false;
    }
    return true;
}

// Recursive-descent evaluator for + - * ( ), numbers and symbols.
class Expression {
public:
    Expression(std::string_view text, const std::map<std::string, int>& symbols) : text_(text), symbols_(symbols) {}

    int evaluate() {
        const int value = sum();
        skipSpace();
        if (pos_ != text_.size()) throw AsmError("unexpected '" + std::string(text_.substr(pos_)) + "' in expression");
        return value;
    }

private:
    void skipSpace() {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_;
    }
    bool accept(char c) {
        skipSpace();
        if (pos_ < text_.size() && text_[pos_] == c) {
            ++pos_;
            return true;
        }
        return false;
    }
    int sum() {
        int value = product();
        for (;;) {
            if (accept('+')) value += product();
            else if (accept('-')) value -= product();
            else return value;
        }
    }
    int product() {
        int value = factor();
        while (accept('*')) value *= factor();
        return value;
    }
    int factor() {
        if (accept('-')) return -factor();
        if (accept('(')) {
            const int value = sum();
            if (!accept(')')) throw AsmError("missing ')'");
            return value;
        }
        skipSpace();
        const std::size_t start = pos_;
        if (pos_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[pos_]))) {
            while (pos_ < text_.size() && std::isalnum(static_cast<unsigned char>(text_[pos_]))) ++pos_;
            return number(text_.substr(start, pos_ - start));
        }
        if (pos_ < text_.size() && isIdentStart(text_[pos_])) {
            while (pos_ < text_.size() && isIdentChar(text_[pos_])) ++pos_;
            const std::string name = lower(text_.substr(start, pos_ - start));
            const auto it = symbols_.find(name);
            if (it == symbols_.end()) throw AsmError("unknown name '" + name + "'");
            return it->second;
        }
        throw AsmError(text_.empty() ? "missing value" : "bad value '" + std::string(text_) + "'");
    }
    static int number(std::string_view word) {
        int base = 10;
        std::string_view digits = word;
        if (word.size() > 2 && word[0] == '0' && (word[1] == 'x' || word[1] == 'X')) {
            base = 16;
            digits = word.substr(2);
        } else if (word.size() > 2 && word[0] == '0' && (word[1] == 'b' || word[1] == 'B')) {
            base = 2;
            digits = word.substr(2);
        }
        long value = 0;
        for (char c : digits) {
            int d = -1;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
            if (d < 0 || d >= base) throw AsmError("bad number '" + std::string(word) + "'");
            value = value * base + d;
            if (value > 0xFFFFFF) throw AsmError("number too big '" + std::string(word) + "'");
        }
        return static_cast<int>(value);
    }

    std::string_view text_;
    const std::map<std::string, int>& symbols_;
    std::size_t pos_ = 0;
};

// Splits on commas (no commas appear inside operands).
std::vector<std::string_view> splitOperands(std::string_view text) {
    std::vector<std::string_view> out;
    text = trim(text);
    if (text.empty()) return out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t comma = text.find(',', start);
        out.push_back(trim(text.substr(start, comma == std::string_view::npos ? std::string_view::npos : comma - start)));
        if (comma == std::string_view::npos) break;
        start = comma + 1;
    }
    for (auto op : out) {
        if (op.empty()) throw AsmError("empty operand");
    }
    return out;
}

// A statement kept from pass 1 for pass 2.
struct Statement {
    int line;
    int address;
    std::string mnemonic;               // lower case
    std::vector<std::string_view> ops;  // as written
};

std::optional<int> registerIndex(std::string_view op) {
    if (op.size() == 2 && (op[0] == 'v' || op[0] == 'V') && std::isxdigit(static_cast<unsigned char>(op[1]))) {
        const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(op[1])));
        return c <= '9' ? c - '0' : c - 'a' + 10;
    }
    return std::nullopt;
}

class Encoder {
public:
    Encoder(const Statement& s, const std::map<std::string, int>& symbols) : s_(s), symbols_(symbols) {}

    std::uint16_t encode() {
        const std::string& m = s_.mnemonic;
        if (m == "cls") return fixed(0x00E0);
        if (m == "ret") return fixed(0x00EE);
        if (m == "sys") return count(1), static_cast<std::uint16_t>(0x0000 | address(0));
        if (m == "call") return count(1), static_cast<std::uint16_t>(0x2000 | address(0));
        if (m == "jp") {
            if (s_.ops.size() == 2) {
                if (reg(0) != 0) throw AsmError("JP with two operands must be 'JP V0, address'");
                return static_cast<std::uint16_t>(0xB000 | address(1));
            }
            return count(1), static_cast<std::uint16_t>(0x1000 | address(0));
        }
        if (m == "se" || m == "sne") {
            count(2);
            const bool se = m == "se";
            if (isReg(1)) return xy(se ? 0x5000 : 0x9000, reg(0), reg(1));
            return xb(se ? 0x3000 : 0x4000, reg(0), byte(1));
        }
        if (m == "skp") return count(1), xb(0xE000, reg(0), 0x9E);
        if (m == "sknp") return count(1), xb(0xE000, reg(0), 0xA1);
        if (m == "ld") return load();
        if (m == "add") {
            count(2);
            if (is(0, "i")) return xb(0xF000, reg(1), 0x1E);
            if (isReg(1)) return xy(0x8004, reg(0), reg(1));
            return xb(0x7000, reg(0), byte(1));
        }
        if (m == "or") return count(2), xy(0x8001, reg(0), reg(1));
        if (m == "and") return count(2), xy(0x8002, reg(0), reg(1));
        if (m == "xor") return count(2), xy(0x8003, reg(0), reg(1));
        if (m == "sub") return count(2), xy(0x8005, reg(0), reg(1));
        if (m == "subn") return count(2), xy(0x8007, reg(0), reg(1));
        if (m == "shr" || m == "shl") {
            if (s_.ops.empty() || s_.ops.size() > 2) throw AsmError(m + " takes 'Vx' or 'Vx, Vy'");
            const int x = reg(0);
            const int y = s_.ops.size() == 2 ? reg(1) : x;
            return xy(m == "shr" ? 0x8006 : 0x800E, x, y);
        }
        if (m == "rnd") return count(2), xb(0xC000, reg(0), byte(1));
        if (m == "drw") {
            count(3);
            const int n = value(2);
            if (n < 0 || n > 15) throw AsmError("sprite height must be 0-15");
            return static_cast<std::uint16_t>(0xD000 | reg(0) << 8 | reg(1) << 4 | n);
        }
        throw AsmError("unknown instruction '" + m + "'");
    }

private:
    std::uint16_t load() {
        count(2);
        if (is(0, "i")) return static_cast<std::uint16_t>(0xA000 | address(1));
        if (is(0, "dt")) return xb(0xF000, reg(1), 0x15);
        if (is(0, "st")) return xb(0xF000, reg(1), 0x18);
        if (is(0, "f")) return xb(0xF000, reg(1), 0x29);
        if (is(0, "b")) return xb(0xF000, reg(1), 0x33);
        if (is(0, "[i]")) return xb(0xF000, reg(1), 0x55);
        const int x = reg(0);
        if (is(1, "dt")) return xb(0xF000, x, 0x07);
        if (is(1, "k")) return xb(0xF000, x, 0x0A);
        if (is(1, "[i]")) return xb(0xF000, x, 0x65);
        if (isReg(1)) return xy(0x8000, x, reg(1));
        return xb(0x6000, x, byte(1));
    }

    std::uint16_t fixed(std::uint16_t op) {
        count(0);
        return op;
    }
    void count(std::size_t n) {
        if (s_.ops.size() != n) {
            throw AsmError(s_.mnemonic + " takes " + std::to_string(n) + " operand" + (n == 1 ? "" : "s") + ", got " +
                           std::to_string(s_.ops.size()));
        }
    }
    bool is(std::size_t i, std::string_view word) const { return lower(s_.ops[i]) == word; }
    bool isReg(std::size_t i) const { return registerIndex(s_.ops[i]).has_value(); }
    int reg(std::size_t i) const {
        const auto r = registerIndex(s_.ops[i]);
        if (!r) throw AsmError("expected a register V0-VF, got '" + std::string(s_.ops[i]) + "'");
        return *r;
    }
    int value(std::size_t i) const { return Expression(s_.ops[i], symbols_).evaluate(); }
    int byte(std::size_t i) const {
        const int v = value(i);
        if (v < -128 || v > 255) throw AsmError("value " + std::to_string(v) + " doesn't fit in a byte");
        return v & 0xFF;
    }
    int address(std::size_t i) const {
        const int v = value(i);
        if (v < 0 || v > 0xFFF) throw AsmError("address " + std::to_string(v) + " is outside 0-0xFFF");
        return v;
    }
    static std::uint16_t xy(int base, int x, int y) { return static_cast<std::uint16_t>(base | x << 8 | y << 4); }
    static std::uint16_t xb(int base, int x, int b) { return static_cast<std::uint16_t>(base | x << 8 | b); }

    const Statement& s_;
    const std::map<std::string, int>& symbols_;
};

}  // namespace

bool assemble(std::string_view source, Assembly& out, std::string& error) {
    out.bytes.clear();
    out.symbols.clear();
    std::vector<Statement> statements;
    int address = kOrigin;
    int lineNumber = 0;

    try {
        // Pass 1: find labels and constants, work out every statement's address.
        std::size_t pos = 0;
        while (pos <= source.size()) {
            std::size_t end = source.find('\n', pos);
            if (end == std::string_view::npos) end = source.size();
            std::string_view line = source.substr(pos, end - pos);
            pos = end + 1;
            ++lineNumber;

            if (const auto semi = line.find(';'); semi != std::string_view::npos) line = line.substr(0, semi);
            line = trim(line);

            // Labels: "name:" at the start of the line.
            while (!line.empty()) {
                const auto colon = line.find(':');
                if (colon == std::string_view::npos || !isIdentifier(trim(line.substr(0, colon)))) break;
                const std::string name = lower(trim(line.substr(0, colon)));
                if (registerIndex(name)) throw AsmError("'" + name + "' is a register name");
                if (!out.symbols.emplace(name, address).second) throw AsmError("'" + name + "' is defined twice");
                line = trim(line.substr(colon + 1));
            }
            if (line.empty()) continue;

            std::size_t split = 0;
            while (split < line.size() && !std::isspace(static_cast<unsigned char>(line[split]))) ++split;
            const std::string first = lower(line.substr(0, split));
            const std::string_view rest = trim(line.substr(split));

            // Constants: "NAME equ expression".
            if (rest.size() > 4 && lower(rest.substr(0, 3)) == "equ" && std::isspace(static_cast<unsigned char>(rest[3]))) {
                if (!isIdentifier(first)) throw AsmError("bad constant name '" + first + "'");
                const int value = Expression(trim(rest.substr(3)), out.symbols).evaluate();
                if (!out.symbols.emplace(first, value).second) throw AsmError("'" + first + "' is defined twice");
                continue;
            }

            Statement s{lineNumber, address, first, splitOperands(rest)};
            if (first == "db") {
                if (s.ops.empty()) throw AsmError("db needs at least one byte");
                address += static_cast<int>(s.ops.size());
            } else if (first == "ds") {
                if (s.ops.size() != 1) throw AsmError("ds takes one count");
                const int n = Expression(s.ops[0], out.symbols).evaluate();
                if (n < 0) throw AsmError("ds count can't be negative");
                address += n;
            } else {
                address += 2;
            }
            if (address > 0x1000) throw AsmError("program doesn't fit in memory (ends past 0xFFF)");
            statements.push_back(std::move(s));
        }

        // Pass 2: encode, now that every label is known.
        for (const Statement& s : statements) {
            lineNumber = s.line;
            if (s.mnemonic == "db") {
                for (auto op : s.ops) {
                    const int v = Expression(op, out.symbols).evaluate();
                    if (v < -128 || v > 255) throw AsmError("value " + std::to_string(v) + " doesn't fit in a byte");
                    out.bytes.push_back(static_cast<std::uint8_t>(v & 0xFF));
                }
            } else if (s.mnemonic == "ds") {
                out.bytes.resize(out.bytes.size() + Expression(s.ops[0], out.symbols).evaluate(), 0);
            } else {
                const std::uint16_t op = Encoder(s, out.symbols).encode();
                out.bytes.push_back(static_cast<std::uint8_t>(op >> 8));
                out.bytes.push_back(static_cast<std::uint8_t>(op & 0xFF));
            }
        }
    } catch (const AsmError& e) {
        error = "line " + std::to_string(lineNumber) + ": " + e.what();
        return false;
    }
    return true;
}

}  // namespace chip8asm
