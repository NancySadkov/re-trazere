; Program entry of LEGGO.EXE and the order of all segments.
; The data segments sit at the same distance from the start of the program as in the 1992 original
; (code 0000, 0CA3, 0D47, 19F4, main data 24BF, 3176, 3A56, 4957), so saved games, segment values and
; memory comparisons stay valid. Code that does not fit in front of 0CA3 follows behind 4B16.

        INCLUDE PAD.INC                 ; PAD_BYTES, computed by scripts/build.py

START_TEXT SEGMENT PARA PUBLIC 'CODE'
START_TEXT ENDS
_TEXT   SEGMENT BYTE PUBLIC 'CODE'
_TEXT   ENDS
S1000   SEGMENT PARA PUBLIC 'S1000'
S1000   ENDS
PADSEG  SEGMENT BYTE PUBLIC 'PAD'
        DB PAD_BYTES DUP (0)
PADSEG  ENDS
S1CA3   SEGMENT PARA PUBLIC 'S1CA3'
S1CA3   ENDS
S1D47   SEGMENT PARA PUBLIC 'S1D47'
S1D47   ENDS
S29F4   SEGMENT PARA PUBLIC 'S29F4'
S29F4   ENDS
_DATA   SEGMENT WORD PUBLIC 'DATA'
_DATA   ENDS
_BSS    SEGMENT WORD PUBLIC 'BSS'
_BSS    ENDS
S4176   SEGMENT PARA PUBLIC 'S4176'
S4176   ENDS
S4A56   SEGMENT PARA PUBLIC 'S4A56'
S4A56   ENDS
S5957   SEGMENT PARA PUBLIC 'S5957'
S5957   ENDS
CODEB   SEGMENT PARA PUBLIC 'CODEB'
CODEB   ENDS
STACKSEG SEGMENT PARA STACK 'STACK'
        PUBLIC _program_stack
_program_stack LABEL BYTE
        DB 1800H DUP (0)
stack_top LABEL WORD
STACKSEG ENDS
ZZEND   SEGMENT PARA PUBLIC 'ZZEND'
        PUBLIC _program_end
_program_end LABEL BYTE
        DB 0
ZZEND   ENDS
DGROUP  GROUP _DATA,_BSS

        EXTRN _program_start:FAR, _program_loop:FAR

START_TEXT SEGMENT
        ASSUME CS:START_TEXT, DS:DGROUP
entry   PROC FAR
        MOV AX,DGROUP
        MOV DS,AX
        CLI
        MOV AX,SEG stack_top
        MOV SS,AX
        MOV SP,OFFSET stack_top
        STI
        CLD
        PUSH ES                         ; program segment prefix
        CALL FAR PTR _program_start
entry   ENDP

; void restart_at(int place)
        PUBLIC _restart_at
_restart_at PROC FAR
        MOV BX,SP
        MOV AX,SS:[BX+4]
        MOV SP,OFFSET stack_top
        PUSH AX
        CALL FAR PTR _program_loop
_restart_at ENDP

; void call_interrupt(int number, Registers far *registers)     numbers 10h, 13h, 21h, 33h only
; void call_with_registers(void far *routine, Registers far *registers)   far call into the sound driver
; Registers: AX +0, BX +2, CX +4, DX +6, SI +8, DI +10, BP +12, DS +14, ES +16, flags after the call +18
        PUBLIC _call_interrupt, _call_with_registers
int10   PROC FAR
        INT 10H
        RET
int10   ENDP
int13   PROC FAR
        INT 13H
        RET
int13   ENDP
int21   PROC FAR
        INT 21H
        RET
int21   ENDP
int33   PROC FAR
        INT 33H
        RET
int33   ENDP

_call_interrupt PROC FAR
        PUSH BP
        MOV BP,SP
        MOV AX,[BP+6]
        MOV DX,OFFSET int10
        CMP AL,10H
        JE @@go
        MOV DX,OFFSET int13
        CMP AL,13H
        JE @@go
        MOV DX,OFFSET int33
        CMP AL,33H
        JE @@go
        MOV DX,OFFSET int21
@@go:   PUSH WORD PTR [BP+10]
        PUSH WORD PTR [BP+8]
        PUSH CS
        PUSH DX
        CALL FAR PTR _call_with_registers
        ADD SP,8
        POP BP
        RET
_call_interrupt ENDP

_call_with_registers PROC FAR
        PUSH BP
        MOV BP,SP
        PUSH SI
        PUSH DI
        PUSH DS
        PUSH CS                         ; return address and target of the call
        MOV AX,OFFSET returned
        PUSH AX
        PUSH WORD PTR [BP+8]
        PUSH WORD PTR [BP+6]
        LDS SI,[BP+10]
        PUSH [SI]
        PUSH [SI+8]
        PUSH [SI+12]
        PUSH [SI+14]
        MOV BX,[SI+2]
        MOV CX,[SI+4]
        MOV DX,[SI+6]
        MOV DI,[SI+10]
        MOV ES,[SI+16]
        POP DS
        POP BP
        POP SI
        POP AX
        RETF                            ; to the target
returned LABEL FAR
        PUSHF
        PUSH AX
        PUSH BX
        PUSH DS
        PUSH BP
        MOV BP,SP                       ; BP, DS, BX, AX, flags, then DS, DI, SI, BP of the caller
        LDS BX,[BP+26]                  ; registers
        MOV [BX+4],CX
        MOV [BX+6],DX
        MOV [BX+8],SI
        MOV [BX+10],DI
        MOV [BX+16],ES
        POP [BX+12]
        POP [BX+14]
        POP [BX+2]
        POP [BX]
        POP [BX+18]
        POP DS
        POP DI
        POP SI
        POP BP
        RET
_call_with_registers ENDP
START_TEXT ENDS
        END entry
