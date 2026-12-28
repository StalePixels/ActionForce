; The tune of the title: two voices of short pulses on the speaker, and drums.
; It plays the original's data from the player's file.
;
; The processor runs at 3.5 MHz here. The loop counts both voices down, D and E.
; When one is at its end, the speaker gives a pulse and the voice starts again.
; Each path takes the original's T-states, so the pitch is right: 124 for a turn
; with no pulse, and 5 + 14 x width more for each pulse.
;
; 50 times a second the interrupt calls tune_step. It reads the notes, and leaves
; the lengths of both waves in B and C, where the loop takes them.

SECTION code_user

PUBLIC _tune_play
PUBLIC tune_step
PUBLIC tune_on

EXTERN _sixty

defc PAGE_TUNE = 50             ; 0xA200 to 0xC1FF of the original
defc OVER = 0x82                ; high byte of an address there, less that at 0x2000
defc FIRST_LOW = 0xAA89 - 0x8200
defc FIRST_HIGH = 0xA9E1 - 0x8200
defc FIRST_DRUM = 0xAB7A - 0x8200
defc NOISE = 0x07D0             ; the drums take their noise from the ROM

; void tune_play(void)
_tune_play:
    push ix
    di
    nextreg 0x07,0              ; 3.5 MHz
    nextreg 0x50,0xFF
    nextreg 0x51,PAGE_TUNE
    ld hl,FIRST_LOW
    ld (low + PLACE),hl
    ld hl,FIRST_HIGH
    ld (high + PLACE),hl
    ld hl,FIRST_DRUM
    ld (drum_place),hl
    ld a,1
    ld (low + COUNT),a
    ld (high + COUNT),a
    ld (drum_count),a
    ld (tune_on),a
    ld hl,0x0A0A
    ld (waves),hl
    ld a,2
    ld (low + WIDTH),a
    ld (high + WIDTH),a
    xor a
    ld (low + LEVEL),a
    ld (high + LEVEL),a
    ld (drums),a
    ld (ended),a
    ld de,0x0101
    ld bc,(waves)
    ei
    halt

turn:                           ; 48 T-states of nothing, and 14
    ld ix,(waves)
    ld ix,(waves)
    nop
    nop
    dec d
    jp nz,high_rest
    ld d,b
    ld a,(high + LEVEL)
    out (0xFE),a
    ld a,(high + WIDTH)         ; one less than the original's
high_pulse:
    dec a
    jp nz,high_pulse
    ret nz                      ; 5 T-states, and never taken
    out (0xFE),a
    jp low_turn
high_rest:
    ld ix,(waves)
    ld ix,(waves)
    nop
    nop
low_turn:
    dec e
    jp nz,turn
    ld e,c
    ld a,(low + LEVEL)
    out (0xFE),a
    ld a,(low + WIDTH)
low_pulse:
    dec a
    jp nz,low_pulse
    ret nz
    out (0xFE),a
    jp turn

; The interrupt comes here when tune_on is set. It keeps all but BC.
tune_step:
    push af
    push de
    push hl
    push ix
    ld a,(_sixty)
    or a
    jr z,step_now
    ld hl,sixth
    dec (hl)
    jr nz,step_now
    ld (hl),6
    jr step_done
step_now:
    ld hl,drum_count
    dec (hl)
    call z,drum
    xor a                       ; any key ends the tune
    in a,(0xFE)
    cpl
    and 0x1F
    ld hl,ended
    or (hl)
    jr nz,finish
    ld ix,low
    dec (ix + COUNT)
    call z,note
    ld ix,high
    dec (ix + COUNT)
    call z,note
step_done:
    ld a,(high + WAVE)
    ld b,a
    ld a,(low + WAVE)
    ld c,a
    pop ix
    pop hl
    pop de
    pop af
    ret

; Out of the interrupt and of tune_play.
finish:
    xor a
    ld (tune_on),a
    out (0xFE),a
    pop ix
    pop hl
    pop de
    pop af
    pop hl                      ; the return to the interrupt routine
    pop hl                      ; what it kept: HL and AF
    pop hl
    pop hl                      ; the place in the loop
    nextreg 0x07,3
    ld hl,leave
    push hl
    ei
    reti
leave:
    pop ix
    ret

; The next note of the voice at IX. A byte below 9 is an order.
note:
    ld l,(ix + PLACE)
    ld h,(ix + PLACE + 1)
note_next:
    ld a,(hl)
    inc hl
    cp 9
    jr c,order
    ld (ix + WAVE),a
    srl a
    srl a
    dec a
    ld (ix + WIDTH),a
    ld a,(hl)
    inc hl
    ld (ix + COUNT),a
note_end:
    ld (ix + PLACE),l
    ld (ix + PLACE + 1),h
    ret

order:
    or a
    jr z,order_end
    dec a
    jr z,order_on
    dec a
    jr z,order_off
    dec a
    jr z,order_call
    dec a
    jr z,order_back
    dec a
    jr z,order_go
    dec a
    jr z,order_drums
    dec a
    jr z,order_no_drums
    ld a,(hl)                   ; 8: where the drums are
    inc hl
    ld (drum_place),a
    ld a,(hl)
    inc hl
    sub OVER
    ld (drum_place + 1),a
    jp note_next
order_end:
    ld a,1
    ld (ended),a
    ld (ix + COUNT),a
    ret
order_on:
    ld (ix + LEVEL),0x18
    jp note_next
order_off:
    ld (ix + LEVEL),0
    jp note_next
order_call:
    push hl
    inc hl
    inc hl
    ld (ix + BACK),l
    ld (ix + BACK + 1),h
    pop hl
order_go:
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    ld a,h
    sub OVER
    ld h,a
    jp note_next
order_back:
    ld l,(ix + BACK)
    ld h,(ix + BACK + 1)
    jp note_next
order_drums:
    ld a,1
    ld (drums),a
    ld (drum_count),a
    jp note_next
order_no_drums:
    xor a
    ld (drums),a
    jp note_next

; --- drums: 0 a hiss, 1 a hiss and a snare, 2 a kick, 3 go to an address ---
drum:
    ld a,(drums)
    or a
    ret z
    ld hl,(drum_place)
drum_next:
    ld a,(hl)
    inc hl
    cp 3
    jr nz,drum_play
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    ld a,h
    sub OVER
    ld h,a
    jr drum_next
drum_play:
    push hl
    cp 1
    jr z,drum_snare
    jr nc,drum_kick
    call hiss
    jr drum_done
drum_snare:
    call hiss
    ld hl,NOISE                 ; the pauses grow: a noise that falls
    ld bc,0x3C00
snare_one:
    ld a,(hl)
    inc hl
    and 0x18
    out (0xFE),a
    ld a,c
    inc c
snare_wait:
    dec a
    jp nz,snare_wait
    djnz snare_one
    jr drum_done
drum_kick:
    ld bc,0x2518                ; the off times get shorter, the on times longer
kick_one:
    xor a
    out (0xFE),a
    ld a,b
kick_off:
    dec a
    jr nz,kick_off
    ld a,0x18
    out (0xFE),a
    ld a,c
    add a,4
    ld c,a
kick_on:
    dec a
    jr nz,kick_on
    djnz kick_one
drum_done:
    pop hl
    ld a,(hl)
    inc hl
    ld (drum_count),a
    ld (drum_place),hl
    ret

; A bit of the ROM and the refresh register move the speaker together. When both are
; the same the hiss is over, so its length is a chance. 60 T-states for each.
hiss:
    ld hl,NOISE
    ld b,0
hiss_one:
    ld c,(hl)
    inc l
    ld a,r
    xor c
    ret z
    and 0x18
    out (0xFE),a
    djnz hiss_one
    ret

SECTION bss_user

defc PLACE = 0
defc BACK = 2
defc COUNT = 4
defc WAVE = 5
defc WIDTH = 6
defc LEVEL = 7

low:        defs 8
high:       defs 8
waves:      defs 2
drum_place: defs 2
drum_count: defs 1
drums:      defs 1
ended:      defs 1
sixth:      defs 1
tune_on:    defs 1
