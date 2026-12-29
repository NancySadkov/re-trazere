; The entries of the speaker driver: far calls to offset 0 (every timer tick) and 4 (initialise).
        INCLUDE r42.inc

        EXTRN   PLAYER_TICK:NEAR, PLAYER_INIT:NEAR

ENTRY SEGMENT BYTE PUBLIC 'DRIVER'                      ; 0000
        ASSUME  CS:DGROUP
        CALL    NEAR PTR DGROUP:TICK_ENTRY
        RETF
        CALL    NEAR PTR DGROUP:INIT_ENTRY              ; 0004
        RETF
ENTRY ENDS

TICK SEGMENT BYTE PUBLIC 'DRIVER'                       ; 006a
        ASSUME  CS:DGROUP
TICK_ENTRY LABEL NEAR                                   ; keeps all registers; BP is not used
        PUSH    AX
        PUSH    BX
        PUSH    CX
        PUSH    DX
        PUSH    SI
        PUSH    DI
        PUSH    DS
        PUSH    CS
        POP     DS
        CALL    NEAR PTR DGROUP:PLAYER_TICK
        POP     DS
        POP     DI
        POP     SI
        POP     DX
        POP     CX
        POP     BX
        POP     AX
        RET
TICK ENDS

INIT SEGMENT BYTE PUBLIC 'DRIVER'
        ASSUME  CS:DGROUP
INIT_ENTRY LABEL NEAR                                   ; AL = 1, other registers unchanged
        PUSH    DX
        CALL    NEAR PTR DGROUP:PLAYER_INIT
        POP     DX
        RET
INIT ENDS
        END
