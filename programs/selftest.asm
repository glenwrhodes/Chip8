; selftest.asm - a CHIP-8 program that tests all 35 CHIP-8 instructions.
; Copyright (c) 2026 Tiny Moosh Games Inc.
;
; Each test runs one instruction, checks what it did (including VF, which
; follows the original COSMAC VIP) and records pass or fail. Then the results
; appear as a 7 x 5 grid, one cell per instruction in opcode order, labelled
; with the instruction's first hex digit:
;
;   0 0 0 1 2 3 4     00E0 00EE 0NNN 1NNN 2NNN 3XNN 4XNN
;   5 6 7 8 8 8 8     5XY0 6XNN 7XNN 8XY0 8XY1 8XY2 8XY3
;   8 8 8 8 8 9 A     8XY4 8XY5 8XY6 8XY7 8XYE 9XY0 ANNN
;   B C D E E F F     BNNN CXNN DXYN EX9E EXA1 FX07 FX0A
;   F F F F F F F     FX15 FX18 FX1E FX29 FX33 FX55 FX65
;
; A pass shows the digit; a fail shows it inverted (dark on a lit block).
; The three key cells (EX9E, EXA1, FX0A) show a checker pattern until any key
; is pressed and released.
;
; Every test exits to the next one as soon as a check fails, so a failed
; test simply never records its pass. The checks only use instructions tested
; before them where possible: jumps and skips first, loads and stores (used to
; read results back) next.
;
; Results are stored at "results", one byte per instruction (1 = pass), so a
; host can read them too.

RESULT_COUNT equ 35

R_00E0 equ 0
R_00EE equ 1
R_0NNN equ 2
R_1NNN equ 3
R_2NNN equ 4
R_3XNN equ 5
R_4XNN equ 6
R_5XY0 equ 7
R_6XNN equ 8
R_7XNN equ 9
R_8XY0 equ 10
R_8XY1 equ 11
R_8XY2 equ 12
R_8XY3 equ 13
R_8XY4 equ 14
R_8XY5 equ 15
R_8XY6 equ 16
R_8XY7 equ 17
R_8XYE equ 18
R_9XY0 equ 19
R_ANNN equ 20
R_BNNN equ 21
R_CXNN equ 22
R_DXYN equ 23
R_EX9E equ 24
R_EXA1 equ 25
R_FX07 equ 26
R_FX0A equ 27
R_FX15 equ 28
R_FX18 equ 29
R_FX1E equ 30
R_FX29 equ 31
R_FX33 equ 32
R_FX55 equ 33
R_FX65 equ 34

; Grid layout: column c, row r is at x = 3 + 9c, y = 1 + 6r (see cell_xy)
X0 equ 3
X1 equ 12
X2 equ 21
X3 equ 30
X4 equ 39
X5 equ 48
X6 equ 57

; ---------------------------------------------------------------- jumps, skips

t_1nnn:                         ; JP: jumps over an instruction
    LD V1, 0
    JP t1_target
    LD V1, 0xEE
t1_target:
    SE V1, 0
    JP t_3xnn
    LD I, results + R_1NNN
    LD V0, 1
    LD [I], V0

t_3xnn:                         ; SE Vx, byte
    LD V1, 0x5A
    SE V1, 0x5A                 ; equal: must skip
    JP t_4xnn
    SE V1, 0x5B                 ; not equal: must not skip
    JP t3_ok
    JP t_4xnn
t3_ok:
    LD I, results + R_3XNN
    LD V0, 1
    LD [I], V0

t_4xnn:                         ; SNE Vx, byte
    LD V1, 0x5A
    SNE V1, 0x5B                ; not equal: must skip
    JP t_6xnn
    SNE V1, 0x5A                ; equal: must not skip
    JP t4_ok
    JP t_6xnn
t4_ok:
    LD I, results + R_4XNN
    LD V0, 1
    LD [I], V0

t_6xnn:                         ; LD Vx, byte, including VF
    LD V3, 0x12
    LD VE, 0xFE
    LD VF, 0x34
    SE V3, 0x12
    JP t_7xnn
    SE VE, 0xFE
    JP t_7xnn
    SE VF, 0x34
    JP t_7xnn
    LD I, results + R_6XNN
    LD V0, 1
    LD [I], V0

t_7xnn:                         ; ADD Vx, byte: wraps, VF untouched
    LD VF, 0x77
    LD V2, 0xFE
    ADD V2, 3
    SE V2, 1
    JP t_5xy0
    SE VF, 0x77
    JP t_5xy0
    ADD V2, 0x10
    SE V2, 0x11
    JP t_5xy0
    LD I, results + R_7XNN
    LD V0, 1
    LD [I], V0

t_5xy0:                         ; SE Vx, Vy
    LD V1, 0x42
    LD V2, 0x42
    LD V3, 0x43
    SE V1, V2                   ; equal: must skip
    JP t_9xy0
    SE V1, V3                   ; not equal: must not skip
    JP t5_ok
    JP t_9xy0
t5_ok:
    LD I, results + R_5XY0
    LD V0, 1
    LD [I], V0

t_9xy0:                         ; SNE Vx, Vy
    LD V1, 0x42
    LD V2, 0x42
    LD V3, 0x43
    SNE V1, V3                  ; not equal: must skip
    JP t_8xy0
    SNE V1, V2                  ; equal: must not skip
    JP t9_ok
    JP t_8xy0
t9_ok:
    LD I, results + R_9XY0
    LD V0, 1
    LD [I], V0

; ---------------------------------------------------------------- arithmetic

t_8xy0:                         ; LD Vx, Vy: VF untouched
    LD V1, 0
    LD V2, 0x99
    LD VF, 0x55
    LD V1, V2
    SE V1, 0x99
    JP t_8xy1
    SE V2, 0x99
    JP t_8xy1
    SE VF, 0x55
    JP t_8xy1
    LD I, results + R_8XY0
    LD V0, 1
    LD [I], V0

t_8xy1:                         ; OR: VF reset to 0
    LD V1, 0xC0
    LD V2, 0xA0
    LD VF, 0x55
    OR V1, V2
    SE V1, 0xE0
    JP t_8xy2
    SE VF, 0
    JP t_8xy2
    LD I, results + R_8XY1
    LD V0, 1
    LD [I], V0

t_8xy2:                         ; AND: VF reset to 0
    LD V1, 0xC0
    LD V2, 0xA0
    LD VF, 0x55
    AND V1, V2
    SE V1, 0x80
    JP t_8xy3
    SE VF, 0
    JP t_8xy3
    LD I, results + R_8XY2
    LD V0, 1
    LD [I], V0

t_8xy3:                         ; XOR: VF reset to 0
    LD V1, 0xC0
    LD V2, 0xA0
    LD VF, 0x55
    XOR V1, V2
    SE V1, 0x60
    JP t_8xy4
    SE VF, 0
    JP t_8xy4
    LD I, results + R_8XY3
    LD V0, 1
    LD [I], V0

t_8xy4:                         ; ADD Vx, Vy: VF = carry
    LD V1, 200
    LD V2, 100
t_8xy4_op:
    ADD V1, V2                  ; 300: carry
    SE V1, 44
    JP t_8xy5
    SE VF, 1
    JP t_8xy5
    LD V1, 200
    LD V2, 55
    ADD V1, V2                  ; 255: no carry
    SE V1, 255
    JP t_8xy5
    SE VF, 0
    JP t_8xy5
    LD VF, 200                  ; VF as the target: the flag wins
    LD V2, 100
    ADD VF, V2
    SE VF, 1
    JP t_8xy5
    LD I, results + R_8XY4
    LD V0, 1
    LD [I], V0

t_8xy5:                         ; SUB Vx, Vy: VF = 1 when there's no borrow
    LD V1, 10
    LD V2, 3
    SUB V1, V2
    SE V1, 7
    JP t_8xy6
    SE VF, 1
    JP t_8xy6
    LD V1, 3
    LD V2, 10
    SUB V1, V2                  ; borrow
    SE V1, 249
    JP t_8xy6
    SE VF, 0
    JP t_8xy6
    LD V1, 5
    LD V2, 5
    SUB V1, V2                  ; equal: no borrow
    SE V1, 0
    JP t_8xy6
    SE VF, 1
    JP t_8xy6
    LD I, results + R_8XY5
    LD V0, 1
    LD [I], V0

t_8xy6:                         ; SHR Vx, Vy: Vx = Vy >> 1, VF = bit shifted out
    LD V1, 0xFF                 ; Vx's old value doesn't matter
    LD V2, 0x05
    SHR V1, V2
    SE V1, 2
    JP t_8xy7
    SE VF, 1
    JP t_8xy7
    LD V2, 0x04
    SHR V1, V2
    SE V1, 2
    JP t_8xy7
    SE VF, 0
    JP t_8xy7
    LD I, results + R_8XY6
    LD V0, 1
    LD [I], V0

t_8xy7:                         ; SUBN Vx, Vy: Vx = Vy - Vx, VF = no borrow
    LD V1, 3
    LD V2, 10
    SUBN V1, V2
    SE V1, 7
    JP t_8xye
    SE VF, 1
    JP t_8xye
    LD V1, 10
    LD V2, 3
    SUBN V1, V2                 ; borrow
    SE V1, 249
    JP t_8xye
    SE VF, 0
    JP t_8xye
    LD I, results + R_8XY7
    LD V0, 1
    LD [I], V0

t_8xye:                         ; SHL Vx, Vy: Vx = Vy << 1, VF = bit shifted out
    LD V1, 0
    LD V2, 0x81
    SHL V1, V2
    SE V1, 2
    JP t_annn
    SE VF, 1
    JP t_annn
    LD V1, 0xFF
    LD V2, 0x40
    SHL V1, V2
    SE V1, 0x80
    JP t_annn
    SE VF, 0
    JP t_annn
    LD I, results + R_8XYE
    LD V0, 1
    LD [I], V0

; ---------------------------------------------------------------- memory

t_annn:                         ; LD I, addr (read back with LD Vx, [I])
    LD I, data4
    LD V0, [I]
    SE V0, 0x11
    JP t_fx65
    LD I, data4 + 2
    LD V0, [I]
    SE V0, 0x33
    JP t_fx65
    LD I, results + R_ANNN
    LD V0, 1
    LD [I], V0

t_fx65:                         ; LD Vx, [I]: loads V0..Vx, I moves on by x + 1
    LD V3, 0xEE
    LD I, data4
    LD V2, [I]
    SE V0, 0x11
    JP t_fx55
    SE V1, 0x22
    JP t_fx55
    SE V2, 0x33
    JP t_fx55
    SE V3, 0xEE                 ; not loaded
    JP t_fx55
    LD V0, [I]                  ; I now points at data4 + 3
    SE V0, 0x44
    JP t_fx55
    LD I, results + R_FX65
    LD V0, 1
    LD [I], V0

t_fx55:                         ; LD [I], Vx: stores V0..Vx, I moves on by x + 1
    LD I, buf
    LD V0, 0xA1
    LD V1, 0xB2
    LD V2, 0xC3
    LD [I], V2
    LD V0, [I]                  ; I now points at buf + 3, which holds 0x5A
    SE V0, 0x5A
    JP t_fx1e
    LD I, buf
    LD V3, [I]
    SE V0, 0xA1
    JP t_fx1e
    SE V1, 0xB2
    JP t_fx1e
    SE V2, 0xC3
    JP t_fx1e
    SE V3, 0x5A                 ; not overwritten
    JP t_fx1e
    LD I, results + R_FX55
    LD V0, 1
    LD [I], V0

t_fx1e:                         ; ADD I, Vx: VF untouched
    LD I, data4
    LD V1, 3
    LD VF, 0x66
    ADD I, V1
    LD V0, [I]
    SE V0, 0x44
    JP t_fx33
    SE VF, 0x66
    JP t_fx33
    LD I, results + R_FX1E
    LD V0, 1
    LD [I], V0

t_fx33:                         ; LD B, Vx: hundreds, tens, ones at I; I unchanged
    LD V5, 254
    LD I, buf
    LD B, V5
    LD V0, [I]                  ; I must still point at buf
    SE V0, 2
    JP t_fx29
    LD I, buf
    LD V2, [I]
    SE V1, 5
    JP t_fx29
    SE V2, 4
    JP t_fx29
    LD V5, 7
    LD I, buf
    LD B, V5
    LD V2, [I]
    SE V0, 0
    JP t_fx29
    SE V1, 0
    JP t_fx29
    SE V2, 7
    JP t_fx29
    LD I, results + R_FX33
    LD V0, 1
    LD [I], V0

t_fx29:                         ; LD F, Vx: I = font glyph for the low nibble of Vx
    LD V6, 7
    LD F, V6
    LD V4, [I]                  ; "7" is F0 10 20 40 40
    SE V0, 0xF0
    JP t_2nnn
    SE V1, 0x10
    JP t_2nnn
    SE V2, 0x20
    JP t_2nnn
    SE V3, 0x40
    JP t_2nnn
    SE V4, 0x40
    JP t_2nnn
    LD V6, 0x1A                 ; only the low nibble counts: "A" is F0 90 F0 90 90
    LD F, V6
    LD V4, [I]
    SE V0, 0xF0
    JP t_2nnn
    SE V1, 0x90
    JP t_2nnn
    SE V2, 0xF0
    JP t_2nnn
    SE V3, 0x90
    JP t_2nnn
    SE V4, 0x90
    JP t_2nnn
    LD I, results + R_FX29
    LD V0, 1
    LD [I], V0

; ---------------------------------------------------------------- flow

t_2nnn:                         ; CALL: runs the subroutine (which calls another)
    LD V1, 0
    LD V2, 0
    LD V3, 0
    CALL sub_outer
    SE V1, 1
    JP t_00ee
    SE V2, 2
    JP t_00ee
    LD I, results + R_2NNN
    LD V0, 1
    LD [I], V0

t_00ee:                         ; RET: we got back here, and the inner return
    SE V3, 3                    ; landed back inside sub_outer
    JP t_0nnn
    LD I, results + R_00EE
    LD V0, 1
    LD [I], V0

t_0nnn:                         ; SYS addr: machine-code call, ignored
    LD V1, 0x24
    LD VF, 0x11
    SYS 0x300
    SE V1, 0x24
    JP t_bnnn
    SE VF, 0x11
    JP t_bnnn
    LD I, results + R_0NNN
    LD V0, 1
    LD [I], V0

t_bnnn:                         ; JP V0, addr: jumps to addr + V0
    LD V0, 4
    LD V1, 0
    JP V0, b_table
b_back:
    SE V1, 0xBB
    JP t_cxnn
    LD I, results + R_BNNN
    LD V0, 1
    LD [I], V0

t_cxnn:                         ; RND Vx, byte: masked, and actually varies
    LD V3, 0xF0
    LD V5, 8
cx_mask:
    RND V1, 0x0F
    AND V1, V3                  ; nothing may show above the mask
    SE V1, 0
    JP t_fx15
    ADD V5, -1
    SE V5, 0
    JP cx_mask
    RND V4, 0xFF
    LD V5, 16
cx_vary:
    RND V1, 0xFF
    SE V1, V4
    JP cx_ok                    ; a different value: it varies
    ADD V5, -1
    SE V5, 0
    JP cx_vary
    JP t_fx15                   ; the same value 17 times: fail
cx_ok:
    LD I, results + R_CXNN
    LD V0, 1
    LD [I], V0

; ---------------------------------------------------------------- timers

t_fx15:                         ; LD DT, Vx (read back with LD Vx, DT)
    LD V1, 10
    LD DT, V1
    LD V2, DT
    SE V2, 10
    JP fx15_nine
    JP fx15_ok
fx15_nine:                      ; a tick may have fallen in between
    SE V2, 9
    JP t_fx07
fx15_ok:
    LD I, results + R_FX15
    LD V0, 1
    LD [I], V0

t_fx07:                         ; LD Vx, DT: reads a timer that counts down to 0
    LD V1, 5
    LD DT, V1
    LD V2, DT
    SE V2, 0                    ; must not read 0 straight away
    JP fx07_started
    JP t_fx18
fx07_started:
    LD V3, 0                    ; gives up after 256 polls
fx07_poll:
    LD V2, DT
    SE V2, 0
    JP fx07_more
    JP fx07_ok
fx07_more:
    ADD V3, 1
    SE V3, 0
    JP fx07_poll
    JP t_fx18                   ; never reached 0
fx07_ok:
    LD I, results + R_FX07
    LD V0, 1
    LD [I], V0

t_fx18:                         ; LD ST, Vx. No instruction reads the sound timer
    LD V1, 3                    ; back, so this checks it runs and leaves the
    LD V2, 0x21                 ; registers and the delay timer alone. (The unit
    LD VF, 0x31                 ; tests check the sound timer from outside.)
    LD V3, 40
    LD DT, V3
    LD ST, V1
    SE V1, 3
    JP t_dxyn
    SE V2, 0x21
    JP t_dxyn
    SE VF, 0x31
    JP t_dxyn
    LD V4, DT
    SE V4, 40
    JP fx18_dt
    JP fx18_ok
fx18_dt:
    SE V4, 39
    JP t_dxyn
fx18_ok:
    LD I, results + R_FX18
    LD V0, 1
    LD [I], V0

; ---------------------------------------------------------------- screen

t_dxyn:                         ; DRW: XOR drawing, VF = collision, wrap and clip
    CLS
    LD I, pixel
    LD V1, 10
    LD V2, 5
    DRW V1, V2, 1               ; lights (10, 5)
    SE VF, 0
    JP t_00e0
    DRW V1, V2, 1               ; erases it: collision
    SE VF, 1
    JP t_00e0
    DRW V1, V2, 1               ; lights it again: no collision
    SE VF, 0
    JP t_00e0
    LD V1, 74                   ; (74, 37) wraps to (10, 5): collision
    LD V2, 37
    DRW V1, V2, 1
    SE VF, 1
    JP t_00e0
    LD I, two_pixels            ; at x = 63 only the left pixel is on screen;
    LD V1, 63                   ; the right one is clipped, not wrapped to x = 0
    LD V2, 0
    DRW V1, V2, 1
    LD I, pixel
    LD V1, 0
    DRW V1, V2, 1               ; (0, 0) must still be dark
    SE VF, 0
    JP t_00e0
    LD I, results + R_DXYN
    LD V0, 1
    LD [I], V0

t_00e0:                         ; CLS: a lit pixel is dark after clearing
    LD I, pixel
    LD V1, 20
    LD V2, 9
    DRW V1, V2, 1
    CLS
    DRW V1, V2, 1               ; no collision: it had been cleared
    SE VF, 0
    JP t_keys
    LD I, results + R_00E0
    LD V0, 1
    LD [I], V0

; ---------------------------------------------------------------- keys, no key down

t_keys:                         ; every key is up: SKP must not skip, SKNP must
    LD VC, 1                    ; VC = SKP still good, VD = SKNP still good
    LD VD, 1
    LD V5, 0
kup_loop:
    SKP V5
    JP kup_sknp
    LD VC, 0
kup_sknp:
    SKNP V5
    LD VD, 0
    ADD V5, 1
    SE V5, 16
    JP kup_loop

; ---------------------------------------------------------------- show the results

show_results:                   ; draw the cells one by one, 3 frames apart
    CLS
    LD VE, 0
sr_loop:
    LD V0, 3                    ; time the 3 frames from the start of this cell
    LD DT, V0
    SNE VE, R_EX9E
    JP sr_pending
    SNE VE, R_EXA1
    JP sr_pending
    SNE VE, R_FX0A
    JP sr_pending
    CALL draw_cell
    JP sr_tick
sr_pending:
    CALL draw_pending
sr_tick:
    LD V0, DT
    SE V0, 0
    JP sr_tick
    ADD VE, 1
    SE VE, RESULT_COUNT
    JP sr_loop

; ---------------------------------------------------------------- keys, press one

kwait:                          ; scan until some key is down
    LD V5, 0
kscan:
    SKP V5
    JP knext
    JP kfound                   ; SKP skipped for a key that is down: good
knext:
    ADD V5, 1
    SE V5, 16
    JP kscan
    JP kwait
kfound:
    SKNP V5                     ; the key is down: must not skip
    JP kdown_ok
    LD VD, 0
kdown_ok:
    LD I, results + R_EX9E
    LD V0, VC
    LD [I], V0
    LD I, results + R_EXA1
    LD V0, VD
    LD [I], V0
    LD V1, K                    ; waits for the held key to be released
    SE V1, V5
    JP kshow
    LD I, results + R_FX0A
    LD V0, 1
    LD [I], V0
kshow:
    LD VE, R_EX9E
    CALL draw_pending           ; XOR again: erases the checker pattern
    CALL draw_cell
    LD VE, R_EXA1
    CALL draw_pending
    CALL draw_cell
    LD VE, R_FX0A
    CALL draw_pending
    CALL draw_cell

done:
    JP done

; ---------------------------------------------------------------- subroutines

sub_outer:                      ; for the CALL/RET tests
    LD V1, 1
    CALL sub_inner
    LD V3, 3                    ; runs only if sub_inner returned here
    RET
sub_inner:
    LD V2, 2
    RET

b_table:                        ; for the JP V0 test: V0 = 4 lands on the second entry
    LD V1, 0xAA
    JP b_back
    LD V1, 0xBB
    JP b_back

; cell_pos: VA, VB = top-left of cell VE, from the cell_xy table. Uses V0, V1.
cell_pos:
    LD I, cell_xy
    ADD I, VE                   ; two bytes per cell
    ADD I, VE
    LD V1, [I]
    LD VA, V0
    LD VB, V1
    RET

; draw_cell: draws cell VE: its digit, inverted if the test failed.
; Uses V0-V2, VA, VB, VF.
draw_cell:
    CALL cell_pos
    LD I, cell_digits
    ADD I, VE
    LD V0, [I]
    LD F, V0
    DRW VA, VB, 5
    LD I, results
    ADD I, VE
    LD V0, [I]
    SE V0, 0
    RET                         ; passed
    LD V1, VA                   ; failed: XOR a solid block over the digit
    ADD V1, -1
    LD V2, VB
    ADD V2, -1
    LD I, block
    DRW V1, V2, 7
    RET

; draw_pending: XORs the checker pattern onto cell VE.
draw_pending:
    CALL cell_pos
    LD I, checker
    DRW VA, VB, 5
    RET

; ---------------------------------------------------------------- data

cell_digits:                    ; first hex digit of each instruction, in grid order
    db 0x0, 0x0, 0x0, 0x1, 0x2, 0x3, 0x4
    db 0x5, 0x6, 0x7, 0x8, 0x8, 0x8, 0x8
    db 0x8, 0x8, 0x8, 0x8, 0x8, 0x9, 0xA
    db 0xB, 0xC, 0xD, 0xE, 0xE, 0xF, 0xF
    db 0xF, 0xF, 0xF, 0xF, 0xF, 0xF, 0xF
cell_xy:                        ; x, y of each cell
    db X0, 1, X1, 1, X2, 1, X3, 1, X4, 1, X5, 1, X6, 1
    db X0, 7, X1, 7, X2, 7, X3, 7, X4, 7, X5, 7, X6, 7
    db X0, 13, X1, 13, X2, 13, X3, 13, X4, 13, X5, 13, X6, 13
    db X0, 19, X1, 19, X2, 19, X3, 19, X4, 19, X5, 19, X6, 19
    db X0, 25, X1, 25, X2, 25, X3, 25, X4, 25, X5, 25, X6, 25
block:                          ; 6 x 7 solid block, one pixel round a digit
    db 0xFC, 0xFC, 0xFC, 0xFC, 0xFC, 0xFC, 0xFC
checker:                        ; "waiting for a key"
    db 0xA0, 0x50, 0xA0, 0x50, 0xA0
pixel:
    db 0x80
two_pixels:
    db 0xC0
data4:
    db 0x11, 0x22, 0x33, 0x44
buf:
    db 0, 0, 0, 0x5A
results:                        ; 1 = passed
    ds RESULT_COUNT
