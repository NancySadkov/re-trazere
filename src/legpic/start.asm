; Program entry of LEGPIC.EXE and the order of all segments.
; The data segments sit at the same distance from the start of the program as in the 1992 original
; (code 0000, unpacker 009B, main data 00FB, names and scripts 104A), so memory comparisons stay valid.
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
S109B   SEGMENT PARA PUBLIC 'S109B'
S109B   ENDS
_DATA   SEGMENT WORD PUBLIC 'DATA'
_DATA   ENDS
_BSS    SEGMENT WORD PUBLIC 'BSS'
_BSS    ENDS
S204A   SEGMENT PARA PUBLIC 'S204A'
S204A   ENDS
CODEB   SEGMENT PARA PUBLIC 'CODEB'
CODEB   ENDS
STACKSEG SEGMENT PARA STACK 'STACK'
        DB 1000H DUP (0)
stack_top LABEL WORD
STACKSEG ENDS
ZZEND   SEGMENT PARA PUBLIC 'ZZEND'
        PUBLIC _program_end
_program_end LABEL BYTE
        DB 0
ZZEND   ENDS
DGROUP  GROUP _DATA,_BSS

        EXTRN _legpic_main:FAR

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
        CALL FAR PTR _legpic_main            ; ends with a DOS call
entry   ENDP
START_TEXT ENDS
        END entry
