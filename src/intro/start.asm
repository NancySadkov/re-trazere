; Program entry of INTRO.EXE and the order of all segments.
; The data segments sit at the same distance from the start of the program as in the 1992 original
; (code 0000, main data 0024, data of the machine check 007F), so memory comparisons stay valid.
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
S104A   SEGMENT PARA PUBLIC 'S104A'
        DB 350H DUP (0)            ; the machine check was here; now it is C code
S104A   ENDS
S107F   SEGMENT PARA PUBLIC 'S107F'
S107F   ENDS
CODEB   SEGMENT PARA PUBLIC 'CODEB'
CODEB   ENDS
STACKSEG SEGMENT PARA STACK 'STACK'
        DB 0C00H DUP (0)
stack_top LABEL WORD
STACKSEG ENDS
ZZEND   SEGMENT PARA PUBLIC 'ZZEND'
        PUBLIC _program_end
_program_end LABEL BYTE
        DB 0
ZZEND   ENDS
DGROUP  GROUP _DATA,_BSS

        EXTRN _intro_main:FAR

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
        CALL FAR PTR _intro_main            ; ends with a DOS call
entry   ENDP
START_TEXT ENDS
        END entry
