; Speed of the processor for classify_cpu_speed (setup.c). In assembly, because the limits there count turns of exactly this loop.

_TEXT   SEGMENT BYTE PUBLIC 'CODE'
        ASSUME CS:_TEXT
        PUBLIC _count_loops_per_tick

BIOS_DATA       EQU 40H
BIOS_TICKS      EQU 6CH                 ; double word, 18.2 times a second

; word count_loops_per_tick(void)       turns of the second loop during one tick
_count_loops_per_tick PROC NEAR
        PUSH BP
        MOV BP,SP
        PUSH SI
        XOR SI,SI
        MOV BX,BIOS_DATA
        MOV ES,BX
        MOV BX,BIOS_TICKS
        MOV DX,ES:[BX+2]
        MOV AX,ES:[BX]
@@wait: CMP DX,ES:[BX+2]                ; to the start of a tick
        JNE @@start
        CMP AX,ES:[BX]
        JE @@wait
@@start:
        MOV DX,ES:[BX+2]
        MOV AX,ES:[BX]
@@count:
        CMP DX,ES:[BX+2]
        JNE @@end
        CMP AX,ES:[BX]
        JNE @@end
        INC SI
        JMP SHORT @@count
@@end:  MOV AX,SI
        POP SI
        POP BP
        RET
_count_loops_per_tick ENDP
_TEXT   ENDS
        END
