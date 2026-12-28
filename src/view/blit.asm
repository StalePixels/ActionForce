; The inner loops of the picture, in bank `view`. Each has its C beside it.

SECTION BANK_17

PUBLIC _sprites_send
PUBLIC _row_turn
PUBLIC _cells_row
PUBLIC _row_left

; void sprites_send(const uint8_t *attributes, uint8_t count) __z88dk_callee
; {
;     z80_outp(0x303B, 0);
;     for (; count; --count) { 5 times: z80_outp(0x0057, *attributes++); }
; }
; Keeps IX and IY.
_sprites_send:
    pop de
    pop hl
    dec sp
    pop af                      ; the count is in A
    push de
    ld bc,0x303B
    ld e,0
    out (c),e
    ld c,0x57
send_one:
    outinb
    outinb
    outinb
    outinb
    outinb
    dec a
    jr nz,send_one
    ret

; void row_turn(uint8_t *row) __z88dk_fastcall
; {
;     uint8_t first = row[0] >> 4;
;     row[0] = row[0] << 4 | row[1] >> 4;  and so on;  row[3] = row[3] << 4 | first;
; }
; Keeps BC, DE, IX and IY.
_row_turn:
    ld a,(hl)
    rrca
    rrca
    rrca
    rrca
    inc hl
    inc hl
    inc hl
    rld                         ; the low half of A goes in at the right
    dec hl
    rld
    dec hl
    rld
    dec hl
    rld
    ret

; void cells_row(uint8_t *to, const uint8_t *codes, const uint8_t *attributes) __z88dk_callee
; {
;     for (n = 27; n; --n) { *to++ = *codes; *to++ = attributes[*codes++]; }
; }
; Keeps IX and IY.
_cells_row:
    pop af
    pop hl                      ; to
    pop de                      ; codes
    pop bc                      ; attributes
    push af
    ld a,27
cell_one:
    push af
    ld a,(de)
    inc de
    ld (hl),a
    inc hl
    push hl
    ld l,a
    ld h,0
    add hl,bc
    ld a,(hl)
    pop hl
    ld (hl),a
    inc hl
    pop af
    dec a
    jr nz,cell_one
    ret

; void row_left(uint8_t *row) __z88dk_fastcall
; {
;     memmove(row, row + 1, 255);
; }
; Keeps IX and IY.
_row_left:
    ld d,h
    ld e,l
    inc hl
    ld bc,255
    ldir
    ret
