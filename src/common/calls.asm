; Interrupts and calls with all registers, for C. Same routines as in START.ASM of LEGGO.
;
; void call_interrupt(int number, Registers far *registers)     numbers 10h, 15h, 21h, 33h only
; void call_with_registers(void far *routine, Registers far *registers)   far call into the sound driver
; Registers: AX +0, BX +2, CX +4, DX +6, SI +8, DI +10, BP +12, DS +14, ES +16, flags after the call +18

CODEB   SEGMENT BYTE PUBLIC 'CODEB'
        ASSUME CS:CODEB
        PUBLIC _call_interrupt, _call_with_registers
int10   PROC FAR
        INT 10H
        RET
int10   ENDP
int15   PROC FAR
        INT 15H
        RET
int15   ENDP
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
        MOV DX,OFFSET int15
        CMP AL,15H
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
CODEB   ENDS
        END
