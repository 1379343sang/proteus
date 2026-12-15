bits 16
cpu 8086
org 0

LED equ 0100h
KEY equ 0102h
SEG_PORT equ 0104h
PPI equ 0106h
T0  equ 0200h
T1  equ 0202h
PIT equ 0206h
PIC equ 0300h
IMR equ 0302h
SEL equ 0400h
WINDOW equ 4000
WAIT_TIME equ 1000
SINGLE_DARK_TIME equ 2000
WAVE_STEP_TIME equ 200
SOLO_KEY equ 01h
DUAL_KEY equ 02h

    cli
    push cs
    pop ds
    xor ax,ax
    mov es,ax
    mov word [es:0180h],timer_irq
    mov word [es:0182h],cs
    mov word [es:0184h],key_irq
    mov word [es:0186h],cs
    mov dx,PPI
    mov al,82h                    ; PA and PC output, PB input
    out dx,al
    mov dx,SEL
    xor al,al
    out dx,al
    mov dx,SEG_PORT
    dec al                        ; active-low segment lines
    out dx,al
    mov dx,PIT
    mov al,34h                    ; counter 0, mode 2, binary, low then high
    out dx,al
    mov dx,T0
    mov ax,1193
    out dx,al
    mov al,ah
    out dx,al
    call start_counter1
    mov dx,PIC
    mov al,13h
    out dx,al
    mov dx,IMR
    mov al,60h
    out dx,al
    mov al,01h
    out dx,al
    mov al,0FCh
    out dx,al
    sti

menu:
    call lamps_off
    call release_keys
    mov ax,403Fh                  ; 0 - 0
    mov bl,3Fh
    call show_glyphs
menu_wait:
    call next_key
    test al,SOLO_KEY | DUAL_KEY
    jz menu_wait
    mov byte [dual],0
    test al,DUAL_KEY
    jz start
    mov byte [dual],1
start:
    mov byte [lives],3
    mov byte [level],0
    mov byte [score_a],0
    mov byte [score_b],0
    mov byte [wins_a],0
    mov byte [wins_b],0
    mov byte [recent],0FFh
    mov byte [previous],0FFh
    mov word [limit],WINDOW
    mov word [hits],0
    mov word [attempts],0
    mov word [best],0FFFFh
    call release_keys
    cmp byte [dual],0
    je single_start
    call show_scores
    jmp next_round
single_start:
    call show_lives
    call level_wave

next_round:
    call lamps_off
    mov ax,WAIT_TIME
    add ax,[ticks]
    mov [deadline],ax
dark_wait:
    call poll_key
    jz dark_check
    cmp byte [dual],0
    je dark_check
    test al,0Fh
    jz penalty_b
    cmp byte [score_a],0
    je penalty_b
    dec byte [score_a]
penalty_b:
    test al,0F0h
    jz penalty_show
    cmp byte [score_b],0
    je penalty_show
    dec byte [score_b]
penalty_show:
    mov word [beep_ms],350
    call show_scores
dark_check:
    mov ax,[ticks]
    sub ax,[deadline]
    js dark_wait_idle
    call release_keys
    jmp choose_target
dark_wait_idle:
    hlt
    jmp dark_wait

choose_target:
    call random_byte
    mov cl,7
    cmp byte [dual],0
    je pick
    mov cl,3
pick:
    and al,cl
    cmp al,[recent]
    je choose_target
    cmp al,[previous]
    je choose_target
    mov ah,[recent]
    mov [previous],ah
    mov [recent],al
    mov cl,al
    mov al,1
    shl al,cl
    cmp byte [dual],0
    je target_ready
    mov ah,al
    mov cl,4
    shl ah,cl
    or al,ah                      ; A and B see the corresponding lamp
target_ready:
    mov [target],al
    cmp byte [dual],0
    jne capture_start
    inc word [attempts]
    push ax
    call show_lives
    or byte [display+2],80h       ; right decimal point marks the live target
    pop ax
capture_start:
    cli
    call lamps
    mov ax,[ticks]
    mov [started],ax
    call read_counter1
    mov [phase_start],ax
    mov byte [pending],0
    sti
active_wait:
    call poll_key
    jnz answer
    mov ax,[ticks]
    sub ax,[started]
    cmp ax,[limit]
    jae timeout
    hlt
    jmp active_wait
answer:
    mov [answer_mask],al
    mov ax,[event_ticks]
    sub ax,[started]
    mov cx,ax
    mov bx,1193
    mul bx
    mov dx,[phase_start]
    sub dx,[event_phase]
    sub dx,ax                     ; signed correction modulo 65536 clocks
    mov ax,cx
    cmp dx,1790
    jg measured
    cmp dx,-1790
    jl measured                   ; use the millisecond count if the sample is inconsistent
    cmp dx,596
    jle phase_negative
    inc ax
phase_negative:
    cmp dx,-596
    jge measured
    test ax,ax
    jz measured
    dec ax
measured:
    cmp ax,[limit]
    jae timeout
    mov [reaction],ax
    call lamps_off
    mov al,[answer_mask]
    mov ah,[target]
    not ah
    test al,ah
    jnz wrong_key
    cmp byte [dual],0
    jne dual_correct
    inc word [hits]
    mov ax,[reaction]
    cmp ax,[best]
    jae single_show
    mov [best],ax
single_show:
    call show_time
    mov ax,SINGLE_DARK_TIME
    call delay
    inc byte [level]
    call level_wave
    cmp byte [level],7
    jae results
    jmp next_round
wrong_key:
    cmp byte [dual],0
    je single_miss
    test al,0Fh
    jz flash_b
    test al,0F0h
    jz flash_a
    mov bl,0FFh
    jmp wrong_flash
flash_b:
    mov bl,0F0h
    jmp wrong_flash
flash_a:
    mov bl,0Fh
wrong_flash:
    call flash
    jmp next_round
timeout:
    call lamps_off
    cmp byte [dual],0
    jne next_round
single_miss:
    dec byte [lives]
    call show_lives
    mov bl,0FFh
    call flash
    mov ax,SINGLE_DARK_TIME
    call delay
    cmp byte [lives],0
    je results
    call release_keys
    jmp choose_target

dual_correct:
    test al,0Fh
    jz award_b
    test al,0F0h                  ; repeat a tied interrupt sample
    jnz next_round
    inc byte [score_a]
    inc byte [wins_a]
    call show_scores
    mov bl,0Fh
    cmp byte [wins_a],3
    je winner
    jmp next_round
award_b:
    inc byte [score_b]
    inc byte [wins_b]
    call show_scores
    mov bl,0F0h
    cmp byte [wins_b],3
    jne next_round
winner:
    call flash
    call release_keys
    call next_key
    jmp menu

results:
    call release_keys
result_loop:
    mov ax,[hits]
    call show_number
    call result_hold
    jc menu
    mov ax,[hits]
    mov bx,100
    mul bx
    div word [attempts]
    call show_number
    call result_hold
    jc menu
    mov ax,[best]
    cmp ax,0FFFFh
    jne result_time
    xor ax,ax
result_time:
    call show_time
    call result_hold
    jnc result_loop
    jmp menu

result_hold:
    mov cx,[ticks]
    add cx,1800
hold_loop:
    call poll_key
    jnz hold_pressed
    mov ax,[ticks]
    sub ax,cx
    jns hold_done
    hlt
    jmp hold_loop
hold_done:
    clc
    ret
hold_pressed:
    stc
    ret

level_wave:
    xor bx,bx
    mov bl,[level]
    shl bx,1
    mov ax,[windows+bx]
    mov [limit],ax
    xor cx,cx
    mov cl,[level]
    inc cl
    mov bl,1
wave_forward:
    call wave_light_pause
    dec cl
    jz wave_reverse_start
    shl bl,1
    jmp wave_forward
wave_reverse_start:
    mov cl,[level]
    jcxz wave_done
wave_reverse:
    shr bl,1
    call wave_light_pause
    loop wave_reverse
wave_done:
    jmp lamps_off
wave_light_pause:
    mov al,bl
    call lamps
    mov ax,WAVE_STEP_TIME
    jmp delay
light_pause:
    mov al,bl
    call lamps
    mov ax,180
    jmp delay
flash:
    mov cx,3
flash_again:
    call light_pause
    call lamps_off
    dec cx
    jz flash_done
    mov ax,180
    call delay
    jmp flash_again
flash_done:
    ret

lamps_off:
    xor al,al
lamps:
    mov dx,LED
    out dx,al
    ret
delay:
    add ax,[ticks]
delay_loop:
    mov dx,[ticks]
    sub dx,ax
    jns delay_end
    hlt
    jmp delay_loop
delay_end:
    ret

release_keys:
    mov dx,KEY
release_wait:
    in al,dx
    cmp al,0FFh
    je released
    hlt
    jmp release_wait
released:
    mov byte [pending],0
    ret
next_key:
    call poll_key
    jnz ready_key
    hlt
    jmp next_key
ready_key:
    ret
poll_key:
    cli
    mov al,[pending]
    mov byte [pending],0
    mov bx,[pressed_at]
    mov [event_ticks],bx
    mov bx,[pressed_phase]
    mov [event_phase],bx
    sti
    test al,al
    ret

start_counter1:
    mov dx,PIT
    mov al,74h                    ; counter 1, mode 2, 65536 clocks
    out dx,al
    mov dx,T1
    xor al,al
    out dx,al
    out dx,al
    ret
read_counter1:
    mov dx,T1                     ; leave the timer IRQ channel untouched
    in al,dx
    mov ah,al
    in al,dx
    xchg al,ah
    ret
random_byte:
    mov dx,PIT
    mov al,40h
    out dx,al
    call read_counter1
    push ax
    call start_counter1           ; restore the 8.17 timer model after a latch command
    pop ax
    xor ax,[ticks]
    xor ax,[seed]
    mov bx,25173
    mul bx
    add ax,13849
    mov [seed],ax
    mov al,ah
    ret

show_time:
    cmp ax,999
    jbe show_number
    mov bx,10                     ; 1000 ms and above show seconds to 0.01 s
    xor dx,dx
    div bx
    call encode_number
    or al,80h                     ; decimal point, e.g. 1.25 seconds
    jmp show_glyphs
show_lives:
    xor ax,ax
    mov al,[lives]
show_number:
    call encode_number
    jmp show_glyphs
encode_number:
    mov bx,10
    xor dx,dx
    div bx
    mov si,dx
    mov cl,[digits+si]
    xor dx,dx
    div bx
    mov si,dx
    mov ch,[digits+si]
    mov si,ax
    mov al,[digits+si]
    mov ah,ch
    mov bl,cl
    ret
show_scores:
    xor bx,bx
    mov bl,[score_a]
    mov al,[digits+bx]
    mov bl,[score_b]
    mov bl,[digits+bx]
    xor ah,ah
show_glyphs:
    pushf
    cli
    mov [display],ax
    mov [display+2],bl
    popf
    ret

timer_irq:
    push ax
    push bx
    push dx
    inc word [ticks]
    call sample_keys
    mov al,[beep_out]
    cmp word [beep_ms],0
    je beep_off
    dec word [beep_ms]
    xor al,8
    jmp scan
beep_off:
    xor al,al
scan:
    mov [beep_out],al
    mov dx,SEL
    out dx,al                     ; disable all anodes before changing segments
    xor bx,bx
    mov bl,[digit]
    mov al,[display+bx]
    not al
    mov dx,SEG_PORT
    out dx,al
    mov al,[anodes+bx]
    or al,[beep_out]
    mov dx,SEL
    out dx,al
    inc bl
    cmp bl,3
    jb scan_store
    xor bl,bl
scan_store:
    mov [digit],bl
    jmp irq_end
key_irq:
    push ax
    push bx
    push dx
    call sample_keys
irq_end:
    mov dx,PIC
    mov al,20h
    out dx,al
    pop dx
    pop bx
    pop ax
    iret
sample_keys:
    mov dx,KEY
    in al,dx
    not al
    mov ah,[held]
    mov [held],al
    not ah
    and al,ah
    jz keys_end
    cmp byte [pending],0
    jne keys_end                 ; one timestamp for the first edge
    mov [pending],al
    mov bx,[ticks]
    mov [pressed_at],bx
    call read_counter1
    mov [pressed_phase],ax
keys_end:
    ret

windows dw 4000,3600,3300,3000,2700,2400,2000,2000
digits db 3Fh,06h,5Bh,4Fh,66h,6Dh,7Dh,07h,7Fh,6Fh
anodes db 1,2,4
display db 0,0,0
digit db 0
beep_out db 0
beep_ms dw 0
ticks dw 0
started dw 0
phase_start dw 0
pressed_at dw 0
pressed_phase dw 0
event_ticks dw 0
event_phase dw 0
deadline dw 0
limit dw WINDOW
reaction dw 0
hits dw 0
attempts dw 0
best dw 0
seed dw 0C617h
held db 0
pending db 0
dual db 0
target db 0
answer_mask db 0
lives db 3
level db 0
score_a db 0
score_b db 0
wins_a db 0
wins_b db 0
recent db 0FFh
previous db 0FFh

