; SKGATE.COM starts SETUP.EXE for scripts/setup_check.py: gives it the keys of the scenario, lets DOS calls fail and logs what the
; program does. DOSBox's DOS can be called again inside a call, so the log is written at once.
; SKGATE.IN:  HEADER; byte length of the command line + the line; word number of failures + the entries (FAULT); words of keys up to 0
;             (low byte: character, high byte 1: kbhit sees it, 2: do the action with this number first, 3: kbhit sees nothing so often); the table of the actions and the
;             actions: 1 = command for COMMAND.COM, 2 = bytes for the data of SETUP, 3 = call of a function of SETUP
; SKGATE.LOG: records: byte type, word length, data. D DOS call, K key asked for (screen), E the program ends (screen), X exit code,
;             I check of the protected track, R result of a called function, A result of a command (0)
; COVER.BIN:  if it is there: SETUP.EXE has INT 3 at the places of the table; COVER.OUT gets a byte 2 for each place that was reached
        .MODEL TINY
        .CODE
        .186
        ORG 100h
FAULT   STRUC
f_ah    DB ?                            ; function
f_how   DB ?                            ; 0: carry and code; 1: only this many bytes are written; 2: critical error first, then code
f_skip  DW ?                            ; calls that go well first
f_times DW ?                            ; then so many fail, 0: all
f_code  DW ?
FAULT   ENDS
HEADER  STRUC
h_drive DB ?                            ; drive with the original disk, FFh none
h_code  DB ?                            ; error of the check in the other drives
h_skip  DW ?                            ; so many checks fail first
h_limit DW ?                            ; paragraphs left to SETUP, 0: all
h_actions DW ?                          ; offset of the table
h_program DB 16 DUP (?)
HEADER  ENDS
start:  mov sp, OFFSET stack_end
        mov bx, OFFSET stack_end + 15
        shr bx, 4
        mov ah, 4ah
        int 21h
        mov ax, 3d00h
        mov dx, OFFSET in_name
        int 21h
        jnc opened
bad:    mov ax, 4c01h
        int 21h
opened: mov bx, ax
        mov ah, 3fh
        mov cx, INPUT_SIZE
        mov dx, OFFSET input
        int 21h
        mov ah, 3eh
        int 21h
        mov ah, 3ch
        xor cx, cx
        mov dx, OFFSET log_name
        int 21h
        jc bad
        mov log, ax
        mov si, OFFSET input + SIZE HEADER      ; command line for EXEC
        mov tail, si
        lodsb
        xor ah, ah
        add si, ax
        inc si                          ; 13 behind it
        lodsw
        mov fault_count, ax
        mov faults, si
        shl ax, 3
        add si, ax
        mov next_key, si
        mov tail_seg, cs
        mov ax, 3521h
        int 21h
        mov WORD PTR old, bx
        mov WORD PTR old + 2, es
        push cs
        pop es
        mov ax, 2521h
        mov dx, OFFSET dos
        int 21h
        mov ax, 3513h
        int 21h
        mov WORD PTR old13, bx
        mov WORD PTR old13 + 2, es
        mov ax, 2513h
        mov dx, OFFSET disk
        int 21h
        push cs
        pop es
        call cover_start
        mov cx, input.h_limit
        jcxz no_limit
        mov ah, 48h
        mov bx, 0ffffh
        pushf
        call cs:old
        sub bx, cx
        jbe no_limit
        dec bx
        mov ah, 48h
        pushf
        call cs:old
no_limit:
        mov quiet, 0
        mov ax, 4b00h
        mov dx, OFFSET input + h_program
        mov bx, OFFSET parameters
        pushf
        call cs:old
        mov ax, cs
        mov ds, ax
        mov es, ax
        mov ss, ax
        mov sp, OFFSET stack_end
        mov ah, 4dh
        pushf
        call old
        mov regs, ax
        mov al, 'X'
        mov cx, 2
        call head
        mov dx, OFFSET regs
        call put
        call cover_end
        lds dx, cs:old13
        mov ax, 2513h
        pushf
        call cs:old
        lds dx, cs:old
        mov ax, 2521h
        int 21h
        mov ax, 4c00h
        int 21h

put     PROC                            ; CX bytes at DS:DX to the log
        push bx
        mov bx, cs:log
        mov ah, 40h
        pushf
        call cs:old
        pop bx
        ret
put     ENDP
head    PROC                            ; record AL with CX bytes. DS = CS
        push cx
        mov rec, al
        mov WORD PTR rec + 1, cx
        mov cx, 3
        mov dx, OFFSET rec
        call put
        pop cx
        ret
head    ENDP
screen_segment PROC
        push 40h
        pop es
        mov ax, 0b800h
        cmp BYTE PTR es:[49h], 7
        jne ss1
        mov ax, 0b000h
ss1:    ret
screen_segment ENDP
screen  PROC                            ; record AL: AX, video mode, columns, cursor place and shape, screen
        mov cx, 4008
        call head
        push 40h
        pop es
        mov ax, es:[49h]
        mov regs + 2, ax
        mov ax, es:[50h]
        mov regs + 4, ax
        mov ax, es:[60h]
        mov regs + 6, ax
        mov cx, 8
        mov dx, OFFSET regs
        call put
        call screen_segment
        push ds
        mov ds, ax
        xor dx, dx
        mov cx, 4000
        call put
        pop ds
        ret
screen  ENDP

dos     PROC FAR
        sti
        cld
        cmp cs:quiet, 0
        jne to_dos
        cmp ax, 2503h                   ; SETUP turns INT 3 off
        jne dos1
        cmp cs:cover_segment, 0
        je dos1
        iret
to_dos: jmp cs:old
dos1:   cmp ah, 7
        jne dos2
        jmp key
dos2:   cmp ah, 0bh
        je status
        cmp ah, 4ch
        je dos3
        jmp call_dos
dos3:   pusha
        push ds
        push es
        push cs
        pop ds
        mov regs, ax
        mov al, 'E'
        call screen
        pop es
        pop ds
        popa
        jmp cs:old
status: push bx
        mov bx, cs:next_key
        mov al, 0
        cmp BYTE PTR cs:[bx+1], 3
        jne st2
        dec BYTE PTR cs:[bx]
        jnz st1
        add cs:next_key, 2
        jmp st1
st2:    cmp BYTE PTR cs:[bx+1], 1
        jne st1
        mov al, 0ffh
st1:    pop bx
        iret
key:    pusha
        push ds
        push es
        mov bp, sp                      ; [bp]: ES DS DI SI BP SP BX DX CX AX IP(20) CS(22) flags
        push cs
        pop ds
key_next:
        mov si, next_key
        lodsw
        cmp ah, 2
        je action
        ja key_wait
        mov regs, ax
        mov key_now, ax
        or ax, ax
        je key1
        mov next_key, si
key1:   mov al, 'K'
        call screen
        pop es
        pop ds
        popa
        mov ax, cs:key_now
        or ax, ax
        jz no_key
        mov ah, 7
        cmp al, 0ffh                    ; stands for 0 in front of a special key
        jne key2
        mov al, 0
key2:   iret
no_key: mov ax, 4cfeh                   ; the scenario has no more keys
        jmp cs:old

key_wait: mov next_key, si              ; kbhit was not asked often enough
        jmp key_next
action: mov next_key, si
        xor ah, ah
        shl ax, 1
        mov si, input.h_actions
        add si, ax
        mov si, WORD PTR input[si]
        add si, OFFSET input
        lodsb
        cmp al, 2
        je poke
        ja call_function
        mov command_tail, si
        mov command_segment, cs
        mov quiet, 1
        push cs
        pop es
        mov ax, 4b00h
        mov dx, OFFSET shell
        mov bx, OFFSET command
        push bp
        pushf
        call cs:old
        pop bp
        push cs
        pop ds
        mov quiet, 0
        jc act1
        xor ax, ax
act1:   mov regs, ax
        mov al, 'A'
act2:   mov cx, 2
        call head
        mov dx, OFFSET regs
        call put
        jmp key_next
poke:   mov es, [bp+2]
        lodsw
        mov di, ax
        lodsb
        xor ah, ah
        mov cx, ax
        rep movsb
        jmp key_next

call_function:                          ; offset, number of arguments; each: 0 + word, or 1 + length (even) + text
        lodsw
        mov dx, ax
        lodsb
        xor ah, ah
        mov cx, ax
        mov bx, OFFSET arguments
        jcxz cf_push
cf1:    lodsb
        or al, al
        jne cf_text
        lodsw
        jmp cf_store
cf_text: lodsb
        xor ah, ah
        sub sp, ax                      ; SS = DS of SETUP
        push cx
        mov cx, ax
        mov di, sp
        inc di
        inc di
        push ss
        pop es
        rep movsb
        pop cx
        mov ax, sp
cf_store: mov [bx], ax
        inc bx
        inc bx
        loop cf1
cf_push: mov di, OFFSET arguments
cf2:    cmp di, bx
        jae cf3
        push WORD PTR [di]
        inc di
        inc di
        jmp cf2
cf3:    mov es, [bp+22]                 ; the function returns to CS:0, the start code of SETUP
        mov ax, es:[0]
        mov start_code, ax
        mov ax, es:[2]
        mov start_code + 2, ax
        mov ax, es:[4]
        mov start_code + 4, ax
        mov BYTE PTR es:[0], 0eah
        mov WORD PTR es:[1], OFFSET cf_back
        mov es:[3], cs
        xor ax, ax
        push ax
        push es
        push dx
        mov ds, [bp+2]
        push ds
        pop es
        retf
cf_back: mov sp, bp                     ; functions keep BP
        push cs
        pop ds
        cld
        sti
        mov regs, ax
        mov es, [bp+22]
        mov ax, start_code
        mov es:[0], ax
        mov ax, start_code + 2
        mov es:[2], ax
        mov ax, start_code + 4
        mov es:[4], ax
        mov al, 'R'
        jmp act2

call_dos:
        pusha
        push ds
        push es
        mov bp, sp                      ; [bp]: ES DS DI SI BP SP(10) BX DX CX AX(18) IP CS flags
        push cs
        pop ds
        mov regs, ax
        mov regs + 2, bx
        mov regs + 4, cx
        call screen_segment             ; sum of the screen
        push ds
        mov ds, ax
        xor si, si
        xor dx, dx
        mov cx, 2000
sum:    lodsw
        rol dx, 1
        add dx, ax
        loop sum
        pop ds
        mov regs + 6, dx
        mov al, BYTE PTR regs + 1       ; how many bytes at DS:DX of the caller
        mov cx, regs + 4
        cmp al, 40h
        je length_known
        xor cx, cx
        mov di, OFFSET with_name
        push cs
        pop es
        push cx
        mov cx, with_name_end - with_name
        repne scasb
        pop cx
        jne length_known
        mov di, [bp+14]
        mov es, [bp+2]
        mov cx, 80
        xor al, al
        push di
        repne scasb
        mov cx, di
        pop di
        sub cx, di
length_known:
        mov data_length, cx
        call fault_find                 ; BX: entry or 0
        mov fault_now, bx
        or bx, bx
        je normal
        cmp [bx].f_how, 1
        je short_write
        cmp [bx].f_how, 2
        jne fail
        push bp
        mov ax, [bx].f_code             ; high byte: AH for int 24h
        mov di, ax
        and di, 0ffh
        sub di, 13h
        mov al, 2                       ; drive C
        mov bp, cs
        mov si, OFFSET device
        int 24h
        push cs
        pop ds
        pop bp
        xor ah, ah
        mov critical_answer, ax
        mov bx, fault_now
fail:   mov ax, [bx].f_code
        cmp [bx].f_how, 2
        jne fail1
        xor ah, ah
fail1:        mov result, ax
        mov flags, 1
        jmp done
short_write:
        mov ax, [bx].f_code
        cmp ax, [bp+16]
        jae normal
        mov [bp+16], ax
        or ax, ax
        jnz normal
        mov result, 0
        mov flags, 0
        jmp done
normal: cmp BYTE PTR regs + 1, 17h
        jne normal1
        mov es, [bp+2]
        mov si, [bp+14]
        cmp BYTE PTR es:[si], 0ffh
        jne normal1
        cmp BYTE PTR es:[si+6], 8
        jne normal1
        call rename_label
        mov result, ax
        mov flags, 0
        jmp done
normal1: push regs                      ; a started program calls DOS again
        push regs + 2
        push regs + 4
        push regs + 6
        push data_length
        push fault_now
        mov ax, [bp+18]
        mov bx, [bp+12]
        mov cx, [bp+16]
        mov dx, [bp+14]
        mov si, [bp+6]
        mov di, [bp+4]
        mov es, [bp]
        push [bp+2]
        mov bp, [bp+8]
        pop ds
        pushf
        call cs:old
        pushf
        push bp
        mov bp, sp
        add bp, 16
        mov [bp+18], ax                 ; all results to the caller
        mov [bp+12], bx
        mov [bp+16], cx
        mov [bp+14], dx
        mov [bp+6], si
        mov [bp+4], di
        mov [bp], es
        mov [bp+2], ds
        pop [bp+8]
        push cs
        pop ds
        mov result, ax
        pop ax
        and ax, 1
        mov flags, ax
        pop fault_now
        pop data_length
        pop regs + 6
        pop regs + 4
        pop regs + 2
        pop regs
done:   push cs
        pop ds
        mov ax, result
        mov [bp+18], ax
        and WORD PTR [bp+24], 0fffeh
        mov ax, flags
        or [bp+24], ax
        mov al, 'D'
        mov cx, data_length
        add cx, 14
        call head
        mov cx, 14
        mov dx, OFFSET regs
        call put
        mov critical_answer, 0ffffh
        mov cx, data_length
        jcxz dos_end
        push ds
        mov dx, [bp+14]
        mov ds, [bp+2]
        call put
        pop ds
dos_end:
        pop es
        pop ds
        popa
        iret
dos     ENDP

rename_label PROC                       ; DOSBox-X does not rename labels by FCB (17h): delete and create. ES:SI: FCB. AX: result
        push ds
        push es
        pop ds
        mov dx, si
        mov ah, 13h
        pushf
        call cs:old
        or al, al
        jnz rl_end
        call swap_names
        mov ah, 16h
        pushf
        call cs:old
        call swap_names
rl_end: mov ah, 17h
        pop ds
        ret
rename_label ENDP
swap_names PROC                         ; old name and new name in the FCB DS:SI
        push si
        mov cx, 11
sn1:    mov bl, [si+8]
        xchg bl, [si+24]
        mov [si+8], bl
        inc si
        loop sn1
        pop si
        ret
swap_names ENDP
fault_find PROC
        mov bx, faults
        mov cx, fault_count
        jcxz ff_none
ff1:    mov al, BYTE PTR regs + 1
        cmp [bx].f_ah, al
        jne ff_next
        cmp [bx].f_skip, 0
        je ff_hit
        dec [bx].f_skip
ff_next: add bx, SIZE FAULT
        loop ff1
ff_none: xor bx, bx
        ret
ff_hit: cmp [bx].f_times, 0
        je ff_end
        dec [bx].f_times
        jnz ff_end
        mov [bx].f_ah, 0ffh             ; used up
ff_end: ret
fault_find ENDP

; INT 13h: the check of the original disk (protect.c). No emulator has a disk with such a track
disk    PROC FAR
        cmp ah, 4
        jne disk1
        cmp ch, 39
        je disk2
disk1:  jmp cs:old13
disk2:  push bp
        mov bp, sp
        pusha
        push ds
        push es
        push cs
        pop ds
        mov regs, ax
        mov regs + 2, cx
        mov regs + 4, dx
        mov ah, input.h_code
        cmp dl, input.h_drive
        jne disk3
        cmp input.h_skip, 0
        je disk4
        dec input.h_skip
        jmp disk3
disk4:  xor ah, ah
        cmp cl, 10                      ; the unreadable sector
        jne disk3
        mov ah, 10h
disk3:  xor al, al
        mov regs + 6, ax
        mov al, 'I'
        mov cx, 8
        call head
        mov dx, OFFSET regs
        call put
        mov ax, regs + 6
        pop es
        pop ds
        mov [bp-2], ax                  ; AX of PUSHA
        and WORD PTR [bp+6], 0fffeh
        or ah, ah
        jz disk5
        or WORD PTR [bp+6], 1
disk5:  popa
        pop bp
        iret
disk    ENDP

cover_start PROC                        ; COVER.BIN: number, offsets, original bytes, 0 = first code segment / 1 = the other, one byte each
        mov ax, 3d00h
        mov dx, OFFSET cover_in
        int 21h
        jc cs_end
        mov si, ax
        mov ah, 48h
        mov bx, 0c00h
        int 21h
        jc cs_end
        mov cover_segment, ax
        push ds
        mov ds, ax
        mov bx, si
        mov ah, 3fh
        mov cx, 0bff0h
        xor dx, dx
        int 21h
        mov ah, 3eh
        int 21h
        push cs
        pop ds
        mov ax, 2503h
        mov dx, OFFSET reached
        pushf
        call cs:old
        pop ds
cs_end: ret
cover_start ENDP
cover_end PROC
        cmp cover_segment, 0
        je ce_end
        push ds
        mov ah, 3ch
        xor cx, cx
        mov dx, OFFSET cover_out
        pushf
        call cs:old
        mov bx, ax
        mov ds, cover_segment
        mov cx, ds:[0]
        mov dx, cx
        shl dx, 1
        add dx, cx
        add dx, 2
        mov ah, 40h
        pushf
        call cs:old
        mov ah, 3eh
        pushf
        call cs:old
        pop ds
ce_end: ret
cover_end ENDP
reached PROC FAR                        ; INT 3 in SETUP: puts the byte back and marks the place with 2
        push bp
        mov bp, sp
        pusha
        push ds
        push es
        cld
        mov ax, [bp+4]
        cmp cs:first_segment, 0
        jne re1
        mov cs:first_segment, ax
re1:    xor dl, dl
        cmp ax, cs:first_segment
        je re2
        inc dl
re2:    dec WORD PTR [bp+2]
        mov ax, [bp+2]
        mov es, cs:cover_segment
        mov cx, es:[0]
        mov bx, cx
        mov di, 2
re3:    repne scasw
        jne re_end
        mov si, bx                      ; BX: number, CX: places behind this one
        shl si, 1
        add si, 2
        add si, bx
        sub si, cx
        dec si                          ; its original byte
        cmp es:[si+bx], dl
        jne re3
        mov al, es:[si]
        mov BYTE PTR es:[si+bx], 2
        mov si, [bp+2]
        mov ds, [bp+4]
        mov [si], al
re_end: pop es
        pop ds
        popa
        pop bp
        iret
reached ENDP

with_name DB 4bh, 39h, 3ah, 3bh, 3ch, 3dh, 41h, 43h, 4eh, 56h, 5bh, 9
with_name_end LABEL BYTE
in_name DB 'SKGATE.IN', 0
log_name DB 'SKGATE.LOG', 0
cover_in DB 'COVER.BIN', 0
cover_out DB 'C:\COVER.OUT', 0
cover_segment DW 0
first_segment DW 0
shell   DB 'Z:\COMMAND.COM', 0
command DW 0
command_tail DW 0
command_segment DW 0
        DW 5ch, 0, 6ch, 0
quiet   DB 1                            ; DOS calls that are not of SETUP
start_code DW 3 DUP (0)
arguments DW 12 DUP (0)
old13   DD 0
parameters DW 0
tail    DW 0
tail_seg DW 0
        DW 5ch, 0, 6ch, 0
device  DW -1, -1, 0, 0, 0
        DB 1, 'DISKDEV'
old     DD 0
log     DW 0
fault_count DW 0
faults  DW 0
fault_now DW 0
next_key DW 0
key_now DW 0
data_length DW 0
rec     DB 3 DUP (0)
regs    DW 4 DUP (0)                    ; AX BX CX screen sum
result  DW 0
flags   DW 0
critical_answer DW -1                   ; together 14 bytes
INPUT_SIZE EQU 6000
input   HEADER <>
        DB INPUT_SIZE - SIZE HEADER DUP (0)
        DB 1024 DUP (0)
stack_end LABEL WORD
        END start
