; Program entry of LBOOT.EXE and the order of all segments.
; The data segments sit at the same distance from the start of the program as in the 1992 original
; (code 0000, main data 0024), so memory comparisons stay valid.
; Code that does not fit in front of the data follows behind it.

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
_DATA   SEGMENT WORD PUBLIC 'DATA'
_DATA   ENDS
_BSS    SEGMENT WORD PUBLIC 'BSS'
_BSS    ENDS
CODEB   SEGMENT PARA PUBLIC 'CODEB'
CODEB   ENDS
STACKSEG SEGMENT PARA STACK 'STACK'
        DB 400H DUP (0)
stack_top LABEL WORD
STACKSEG ENDS
ZZEND   SEGMENT PARA PUBLIC 'ZZEND'
        PUBLIC _program_end
_program_end LABEL BYTE
        DB 0
ZZEND   ENDS
DGROUP  GROUP _DATA,_BSS

        EXTRN _lboot_main:FAR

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
        CALL FAR PTR _lboot_main            ; ends with a DOS call
entry   ENDP
START_TEXT ENDS

; word exec_program(char *program_name)
; Runs a program and waits for its end; returns AX. The registers are lost during the call, so SS:SP are kept in the code segment.
        EXTRN _saved_sp:WORD, _saved_ss:WORD, _exec_param_block:BYTE
CODEB   SEGMENT
        ASSUME CS:CODEB
        PUBLIC _exec_program
_exec_program PROC FAR
        PUSH BP
        MOV BP,SP
        PUSH SI
        PUSH DI
        PUSH DS
        MOV DX,[BP+6]
        MOV AX,SEG _saved_sp
        MOV ES,AX
        MOV ES:_saved_sp,SP
        MOV ES:_saved_ss,SS
        MOV AX,DS
        MOV ES,AX
        MOV BX,OFFSET DGROUP:_exec_param_block
        MOV AX,4B00H                    ; DOS EXEC
        INT 21H
        MOV BX,SEG _saved_sp
        MOV ES,BX
        CLI
        MOV SP,ES:_saved_sp
        MOV SS,ES:_saved_ss
        STI
        POP DS
        POP DI
        POP SI
        POP BP
        CLD
        RET
_exec_program ENDP
CODEB   ENDS
        END entry
