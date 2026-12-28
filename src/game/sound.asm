; The speaker sounds of the game and the frame interrupt. The original stops for
; a sound, and so does this. The times are the original's, at 3.5 MHz.

SECTION code_user

PUBLIC _frame_isr
PUBLIC _sound_up
PUBLIC _sound_down
PUBLIC _sound_shot

EXTERN _frames
EXTERN tune_on
EXTERN tune_step

_frame_isr:
    push af
    push hl
    ld hl,_frames
    inc (hl)
    ld a,(tune_on)
    or a
    call nz,tune_step
    pop hl
    pop af
    ei
    reti

; A wave of which the length changes with each half: 33 + 13 x E T-states.
; up: 256, 1, 2 ... 255. down: 256, 255 ... 1.
_sound_up:
    call slow
    ld e,0
up_half:
    out (0xFE),a
    xor 0x10
    ld b,e
up_wait:
    djnz up_wait
    inc e
    jr nz,up_half
    jr fast

_sound_shot:
    call slow
    ld e,35
    jr down_half
_sound_down:
    call slow
    ld e,0
down_half:
    out (0xFE),a
    xor 0x10
    ld b,e
down_wait:
    djnz down_wait
    dec e
    jr nz,down_half
fast:
    xor a
    out (0xFE),a
    nextreg 0x07,3
    ei
    ret

slow:
    di
    nextreg 0x07,0
    xor a
    ret
