; The entry of the driver at offset 0, its stack, arithmetic, and the entry of the Sound Blaster interrupt.
;
; Far call with AH = function (see s00.h), other registers as the function wants them. Returns AX = driver_result and the carry flag
; (error, or nothing to do); all other registers are unchanged. The caller may be the timer interrupt, which can come while a function
; runs: then the tick is only noted (tick_pending) and made up for at the end of the function.
        INCLUDE order.inc

DRV_TICK            EQU 2
DRV_FUNCTION_COUNT  EQU 14
BUSY_POLLS          EQU 10

        EXTRN   SOUND_FUNCTION_TABLE:WORD, DRIVER_RESULT:WORD, CALLER_SS:WORD, CALLER_SP:WORD, SAVED_FLAGS:WORD
        EXTRN   DRIVER_BUSY:BYTE, TICK_PENDING:BYTE
        EXTRN   DRIVER_TICK:NEAR, SB_IRQ:NEAR

ENTRY SEGMENT BYTE PUBLIC 'DRIVER'                      ; 0000
        ASSUME  CS:DGROUP, DS:DGROUP
        PUSH    DS
        PUSH    ES
        PUSH    AX
        PUSH    CX
        PUSH    DX
        PUSH    BX
        PUSH    BP
        PUSH    SI
        PUSH    DI
        PUSHF
        CLD
        PUSH    CS
        POP     DS
        MOV     DI, BUSY_POLLS
        CMP     AH, DRV_TICK
        JNE     POLL
        MOV     DI, 1
POLL:   CMP     DRIVER_BUSY, 0
        JE      FREE
        DEC     DI
        JNZ     POLL
        CMP     AH, DRV_TICK
        JNE     BUSY
        MOV     TICK_PENDING, 0FFH
BUSY:   MOV     DL, 1
        JMP     SHORT LEAVE_DRIVER

FREE:   PUSHF
        POP     DI
        CLI
        MOV     DRIVER_BUSY, 0FFH
        MOV     CALLER_SS, SS
        MOV     CALLER_SP, SP
        MOV     BP, CS                                  ; the stack of the driver
        MOV     SS, BP
        MOV     SP, OFFSET DGROUP:SAVED_FLAGS
        PUSH    DI
        POPF                                            ; interrupts as the caller had them
        CMP     AH, DRV_TICK
        JNE     FUNCTION
        CALL    NEAR PTR DGROUP:DRIVER_TICK
        JMP     SHORT DONE
FUNCTION:
        CMP     AH, DRV_FUNCTION_COUNT
        MOV     SI, AX
        MOV     AL, 1
        JAE     CALLED
        XCHG    AX, SI
        PUSH    AX
        MOV     AL, AH
        XOR     AH, AH
        SHL     AX, 1
        XCHG    AX, SI
        POP     AX
        CALL    WORD PTR SOUND_FUNCTION_TABLE[SI]
CALLED: CMP     TICK_PENDING, 0
        JE      DONE
        PUSH    AX
        CALL    NEAR PTR DGROUP:DRIVER_TICK
        MOV     TICK_PENDING, 0
        POP     AX
DONE:   MOV     DL, AL
        CLI
        MOV     SS, CALLER_SS
        MOV     SP, CALLER_SP
        MOV     DRIVER_BUSY, 0

LEAVE_DRIVER:
        POPF                                            ; the flags of the caller, but
        NEG     DL                                      ; carry = failed
        POP     DI
        POP     SI
        POP     BP
        POP     BX
        POP     DX
        POP     CX
        POP     AX
        MOV     AX, DRIVER_RESULT
        POP     ES
        POP     DS
        RETF
ENTRY ENDS

ARITH SEGMENT BYTE PUBLIC 'DRIVER'
        ASSUME  CS:DGROUP, DS:DGROUP
        PUBLIC  SCALE_8_8, DIVIDE_LONG, MULTIPLY, SB_IRQ_ENTRY

SCALE_8_8 PROC NEAR                                     ; word scale_8_8(word value, word scale): value * scale / 256
        POP     BX
        POP     DX
        POP     AX
        MUL     DX
        MOV     AL, AH
        MOV     AH, DL
        JMP     BX
SCALE_8_8 ENDP

DIVIDE_LONG PROC NEAR                                   ; word divide_long(dword value, word divisor); remainder in DX
        POP     BX
        POP     CX
        POP     AX
        POP     DX
        DIV     CX
        JMP     BX
DIVIDE_LONG ENDP

MULTIPLY PROC NEAR                                      ; dword multiply(word a, word b)
        POP     BX
        POP     DX
        POP     AX
        MUL     DX
        JMP     BX
MULTIPLY ENDP

SB_IRQ_ENTRY LABEL NEAR                                 ; 285e
        PUSH    DS
        PUSH    ES
        PUSH    AX
        PUSH    BX
        PUSH    CX
        PUSH    DX
        PUSH    CS
        POP     DS
        CALL    NEAR PTR DGROUP:SB_IRQ
        POP     DX
        POP     CX
        POP     BX
        POP     AX
        POP     ES
        POP     DS
        IRET
ARITH ENDS
        END
