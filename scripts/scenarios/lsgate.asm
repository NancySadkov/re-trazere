; LSGATE.COM: resident side of scripts/lockstep.py. It loads the game, takes the clock, keyboard and mouse away from the
; hardware and gives them to the game only when the game itself looks at them. scripts/lockstep.py assembles it (TASM).
;
; Sites are INT 3 bytes written over single instructions of the game (addresses come with LSGATE.CFG). A site runs its
; action, then the original instruction is put back, executed in single step and the INT 3 is written again.
; Assembled with /dMULTI it serves the other programs (SELECT, LEGPIC, INTRO, LBOOT with its children): the program is MAIN.EXE,
; LSGATE.MUL has the settings (mul_flags ...), INT 10h is logged and LBOOT may start programs. Without it nothing changes for LEGGO.
; Assembled with /dFAULT, for scenarios with the command fail, it can make chosen DOS calls go wrong.
        .386
        JUMPS
CODE    SEGMENT USE16
        ASSUME CS:CODE,DS:CODE
        ORG 100H
start:  JMP main
        ORG 110H
; ---- control block, the first 690h bytes are the contents of LSGATE.CFG. Offsets are repeated in lockstep.py (CB)
cb      LABEL BYTE
magic           DB 'xxxx'               ; 'LSG1' when ready
go              DW 0                    ; 04 harness: start the game
stop_reason     DW 0                    ; 06 event at which stop_here was reached
stop_mask       DW 0                    ; 08 bit per event number
stop_count      DW 1                    ; 0A stop at the n-th event of stop_mask
ticks           DW 0,0                  ; 0C virtual timer ticks given
ev_total        DW 0,0                  ; 10 events logged
idle_limit      DW 32                   ; 14 input polls without anything else that make an IDLE event
in_tick         DB 0                    ; 16
game_running    DB 0                    ; 17
tick_var        DW 0,0                  ; 18 address of tick_countdown (segment relative to the program until started)
last_countdown  DB 0                    ; 1C
mouse_b         DB 0                    ; 1D
mouse_x         DW 160                  ; 1E
mouse_y         DW 100                  ; 20
q_head          DW 0                    ; 22 input queue, byte offsets
q_tail          DW 0                    ; 24
q_wait          DW 0                    ; 26 ticks before the next queue entry
call_req        DW 0                    ; 28 1 = call a game routine at the next WAIT or IDLE event
call_mode       DW 0                    ; 2A 0 near with registers, 1 far with stack arguments
call_to         DW 0,0                  ; 2C
call_regs       DW 9 DUP (0)            ; 30 AX BX CX DX SI DI BP ES DS
call_nargs      DW 0                    ; 42
call_args       DW 8 DUP (0)            ; 44
ret_regs        DW 7 DUP (0)            ; 54 AX BX CX DX SI DI flags after a call
load_seg        DW 0                    ; 62
site_count      DW 0                    ; 64
arena_top       DW 0                    ; 66
arena_end       DW 0                    ; 68
at_ip           DW 0                    ; 6A place of the event in the game
at_cs           DW 0                    ; 6C
at_sp           DW 0                    ; 6E
at_ss           DW 0                    ; 70
at_ds           DW 0                    ; 72
at_es           DW 0                    ; 74
at_regs         DW 8 DUP (0)            ; 76 AX BX CX DX SI DI BP flags
idle_count      DW 0                    ; 86
idle_fired      DB 0                    ; 88
call_active     DB 0                    ; 89
stop_flag       DW 0                    ; 8A 1 = standing at a stop, the harness sets 0 to go on
driver_seg      DW 0                    ; 8C second block the game allocates
save_size       DW 0                    ; 8E bytes of LSGATE.SAV
video_type      DB 8                    ; 90 what LBOOT leaves at 0000:04F0
locator_type    DB 1                    ; 91
sound_type      DB 0                    ; 92
text_mode       DB 3                    ; 93
allocs          DW 0                    ; 94
arena_seg       DW 0                    ; 96
exit_code       DW 0                    ; 98
save_seg        DW 0                    ; 9A
page_count      DW 0                    ; 9C 4K pages of the program that get a check sum
arena_pages     DW 0                    ; 9E the same for the arena
low_copy        DD 4 DUP (0)            ; A0 0000:04F0-04F7, 0200-0203, 0463-0466 at the stop
        ORG 1C0H
queue           DB 480 DUP (0)          ; op, a, b, c (words)
QUEUE_BYTES     EQU 480
sites           DB 128*8 DUP (0)        ; linear lo, linear hi (byte), type, id, original byte, spare word
cfg_end         LABEL BYTE
page_sums       DD 128 DUP (0)          ; 690 check sums at the last stop, program pages first
ring            DB 512*16 DUP (0)
RING_MASK       EQU 511
IFDEF FAULT                             ; command fail of lockstep.py. An event of a changed call has bit 7 of the function number set
faults          DB 8*16 DUP (0)         ; 2890 AH (0 free, 13h INT 13h), kind, calls to skip, calls to change (FFFF all), value, 4 letters of the name, 4 spare
fault_mark      DB 0
ENDIF

EV_WAIT EQU 1           ; first look at tick_countdown after it was set
EV_IDLE EQU 2           ; loop that only looks at keyboard and mouse
EV_PRES EQU 3           ; present_screen entered
EV_SITE EQU 4           ; other function chosen by the harness
EV_SND  EQU 5           ; call into the sound driver
EV_DOS  EQU 6
EV_STUB EQU 7           ; INT 3 that is not a site: function without a body
EV_CRSH EQU 8           ; divide error or illegal instruction
EV_EXIT EQU 9
EV_FAIL EQU 10
EV_CALL EQU 11          ; requested call returned

rearm           DW 0
old21           DW 0,0
child_ss        DW 0
child_sp        DW 0
dos_ax          DW 0
call_sp         DW 0
my_sp           DW 0
driver_site     DB 8 DUP (0)
params          DW 0,80H,0,5CH,0,6CH,0
init_sp         DW 0
init_ss         DW 0
init_ip         DW 0
init_cs         DW 0
name_cfg        DB 'LSGATE.CFG',0
name_sav        DB 'LSGATE.SAV',0
IFDEF MULTI
name_exe        DB 'MAIN.EXE',0
name_mul        DB 'LSGATE.MUL',0
mul_flags       DW 0                    ; 1 tick_var is an absolute address, 2 decrement 0000:04F6 at each tick (as LBOOT does), 4 memory from DOS, EXEC allowed
mul_arena       DW 0                    ; paragraphs of the arena, save block included
mul_mode        DW 0                    ; video mode before the start, FF none
mul_main        DW 0                    ; paragraphs of the main program when flag 4 is set
MUL_BYTES       EQU 8
EV_VID          EQU 12                  ; INT 10h
EV_EXEC         EQU 13                  ; LBOOT starts a program; it has ended
old10           DW 0,0
exec_depth      DW 0
ex_ss           DW 0
ex_sp           DW 0
ex_load         DW 0
child_name      DB 14 DUP (0)
sit_name        DB 14 DUP (0)
sit_head        DW 4 DUP (0)            ; number of sites, tick_var, spare
ELSE
name_exe        DB 'LEGGO.EXE',0
ENDIF
name_cov        DB 'LSGATE.COV',0

; ---- frame shared by all handlers
FRAME   MACRO
        PUSH BP
        MOV BP,SP
        PUSH AX
        PUSH BX
        PUSH CX
        PUSH DX
        PUSH SI
        PUSH DI
        PUSH DS
        PUSH ES
        CLD
        PUSH CS
        POP DS
        ENDM
UNFRAME MACRO
        POP ES
        POP DS
        POP DI
        POP SI
        POP DX
        POP CX
        POP BX
        POP AX
        POP BP
        ENDM
f_ip    EQU [BP+2]
f_cs    EQU [BP+4]
f_fl    EQU [BP+6]
f_ax    EQU [BP-2]
f_bx    EQU [BP-4]
f_cx    EQU [BP-6]
f_dx    EQU [BP-8]
f_si    EQU [BP-10]
f_di    EQU [BP-12]
f_ds    EQU [BP-14]
f_es    EQU [BP-16]

; ---- log an event. AL event, AH sub number, CX DX SI DI words of the record. Stops when it is due
event   PROC NEAR
        PUSH BX
        PUSH AX
        MOV BX,ev_total
        AND BX,RING_MASK
        SHL BX,4
        MOV WORD PTR ring[BX],AX
        MOV WORD PTR ring[BX+2],CX
        MOV WORD PTR ring[BX+4],DX
        MOV WORD PTR ring[BX+6],SI
        MOV WORD PTR ring[BX+8],DI
        MOV AX,f_ip
        MOV WORD PTR ring[BX+10],AX
        MOV AX,f_cs
        MOV WORD PTR ring[BX+12],AX
        MOV AX,ticks
        MOV WORD PTR ring[BX+14],AX
        ADD ev_total,1
        ADC ev_total+2,0
        POP CX
        XOR CH,CH
        MOV AX,1
        SHL AX,CL
        TEST AX,stop_mask
        JZ ev_out
        CMP CL,EV_IDLE                  ; nothing more will happen without input: stop in any case
        JNE ev_cnt
        MOV stop_count,1
ev_cnt: DEC stop_count
        JNZ ev_out
        CALL stop
ev_out: POP BX
        RET
event   ENDP

; ---- CX = event. Waits until the harness clears stop_flag
stop    PROC NEAR
        MOV stop_reason,CX
        MOV AX,f_ip
        MOV at_ip,AX
        MOV AX,f_cs
        MOV at_cs,AX
        LEA AX,[BP+8]
        MOV at_sp,AX
        MOV at_ss,SS
        MOV AX,f_ds
        MOV at_ds,AX
        MOV AX,f_es
        MOV at_es,AX
        MOV AX,f_ax
        MOV at_regs,AX
        MOV AX,f_bx
        MOV at_regs+2,AX
        MOV AX,f_cx
        MOV at_regs+4,AX
        MOV AX,f_dx
        MOV at_regs+6,AX
        MOV AX,f_si
        MOV at_regs+8,AX
        MOV AX,f_di
        MOV at_regs+10,AX
        MOV AX,[BP]
        MOV at_regs+12,AX
        MOV AX,f_fl
        MOV at_regs+14,AX
        PUSH ES
        PUSH DS
        XOR AX,AX
        MOV ES,AX
        MOV EAX,ES:[4F0H]
        MOV low_copy,EAX
        MOV EAX,ES:[4F4H]
        MOV low_copy+4,EAX
        MOV EAX,ES:[200H]
        MOV low_copy+8,EAX
        MOV EAX,ES:[463H]
        MOV low_copy+12,EAX
        MOV BX,OFFSET page_sums
        MOV DX,load_seg
        MOV BP,page_count
        CALL sums
        MOV DX,CS:arena_seg
        MOV BP,CS:arena_pages
        CALL sums
        POP DS
        POP ES
        MOV BP,at_sp
        SUB BP,8
        MOV stop_flag,1
st_wait:
        CMP stop_flag,0
        JNE st_wait
        RET
stop    ENDP

; ---- sums of BP pages from segment DX to CS:BX
sums    PROC NEAR
        OR BP,BP
        JZ su_out
su_page:
        MOV DS,DX
        XOR SI,SI
        XOR EDI,EDI
        MOV CX,128
su_loop:
        REPT 8
        LODSD
        ADD EDI,EAX
        IMUL EDI,EDI,9E3779B1H
        ROL EDI,13
        ENDM
        LOOP su_loop
        MOV CS:[BX],EDI
        ADD BX,4
        ADD DX,100H
        DEC BP
        JNZ su_page
su_out: RET
sums    ENDP

; ---- one timer tick: input due now, then the timer interrupt of the game
tick    PROC NEAR
        INC in_tick
        CMP q_wait,0
        JE tk_next
        DEC q_wait
        JMP tk_int8
tk_next:
        MOV BX,q_head
        CMP BX,q_tail
        JE tk_int8
        MOV AX,WORD PTR queue[BX]
        MOV CX,WORD PTR queue[BX+2]
        ADD q_head,8
        MOV idle_count,0
        MOV idle_fired,0
        CMP AX,1
        JE tk_key
        CMP AX,2
        JE tk_mouse
        JCXZ tk_next                    ; 3: wait CX ticks, this one included
        DEC CX
        MOV q_wait,CX
        JMP tk_int8
tk_mouse:
        MOV mouse_x,CX
        MOV AX,WORD PTR queue[BX+4]
        MOV mouse_y,AX
        MOV AL,BYTE PTR queue[BX+6]
        MOV mouse_b,AL
        JMP tk_next
tk_key:                                 ; scan code through the keyboard controller, then the keyboard interrupt
        IN AL,60H
        MOV AL,0D2H
        OUT 64H,AL
        MOV AL,CL
        OUT 60H,AL
        MOV CX,0FFFFH
tk_kw:  IN AL,64H
        TEST AL,1
        LOOPZ tk_kw
        INT 9
        JMP tk_next
tk_int8:
        ADD ticks,1
        ADC ticks+2,0
IFDEF MULTI
        TEST mul_flags,2
        JZ tk_own
        XOR AX,AX
        MOV ES,AX
        CMP WORD PTR ES:[4F6H],0
        JE tk_own
        DEC WORD PTR ES:[4F6H]
tk_own:
ENDIF
        INT 8
        CLI
        DEC in_tick
        RET
tick    ENDP

; ---- INT 3
int3h   PROC FAR
        CMP CS:cov_count,0
        JE i3_site
        MOV CS:cov_ax,AX                ; coverage: is it the start of a block? Little stack is used, interrupts are off
        MOV CS:cov_bp,BP
        MOV CS:cov_cx,CX
        MOV CS:cov_di,DI
        MOV CS:cov_es,ES
        MOV BP,SP
        MOV AX,[BP+2]
        CMP AX,CS:load_seg
        JNE i3_not
        MOV AX,[BP]
        DEC AX
        MOV ES,CS:cov_seg
        MOV DI,2
        MOV CX,CS:cov_count
        CLD
        REPNE SCASW
        JNE i3_not
        INC CX                          ; original byte: 2 + 2*count + index, index = count - CX
        MOV DI,CS:cov_count
        MOV AX,DI
        SUB AX,CX
        SHL DI,1
        ADD DI,2
        ADD DI,AX
        MOV AL,ES:[DI]
        DEC WORD PTR [BP]
        LES DI,[BP]
        MOV ES:[DI],AL
        CALL i3_back
        IRET
i3_not: CALL i3_back
i3_site:
        FRAME
        MOV AX,f_cs                     ; linear address of the site in DL:AX
        MOV DL,AH
        SHR DL,4
        SHL AX,4
        MOV BX,f_ip
        DEC BX
        ADD AX,BX
        ADC DL,0
        MOV SI,OFFSET driver_site
        CMP AX,[SI]
        JNE i3_scan
        CMP DL,[SI+2]
        JE i3_found
i3_scan:
        MOV SI,OFFSET sites
        MOV CX,site_count
i3_next:
        CMP AX,[SI]
        JNE i3_no
        CMP DL,[SI+2]
        JE i3_found
i3_no:  ADD SI,8
        LOOP i3_next
        MOV AX,EV_STUB
        OR stop_mask,1 SHL EV_STUB
        MOV stop_count,1
        CALL event
        JMP $
i3_found:
        MOV BYTE PTR [SI+6],1           ; coverage: reached
        PUSH SI
        MOV BL,[SI+3]
        XOR BH,BH
        SHL BX,1
        CALL WORD PTR site_action[BX]
        POP SI
        MOV AX,[SI]
        MOV DI,AX
        AND DI,15
        SHR AX,4
        MOV DH,[SI+2]
        SHL DH,4
        OR AH,DH
        MOV ES,AX
        MOV AL,[SI+5]
        MOV ES:[DI],AL
        MOV rearm,SI
        DEC WORD PTR f_ip
        OR WORD PTR f_fl,100H
        UNFRAME
        IRET
int3h   ENDP
i3_back PROC NEAR
        MOV ES,CS:cov_es
        MOV DI,CS:cov_di
        MOV CX,CS:cov_cx
        MOV BP,CS:cov_bp
        MOV AX,CS:cov_ax
        RET
i3_back ENDP
cov_count       DW 0
cov_seg         DW 0
cov_ax          DW 0
cov_bp          DW 0
cov_cx          DW 0
cov_di          DW 0
cov_es          DW 0
site_action     DW act_none,act_tick,act_input,act_entry,act_trap,act_driver
IFDEF MULTI
                DW act_frame
act_frame:                              ; the program waits for the screen: a frame without a countdown
        CMP in_tick,0
        JNE act_none
        MOV AX,EV_WAIT
        CALL event
        CALL do_call
        MOV idle_count,0
        MOV idle_fired,0
        JMP tick
ENDIF

act_none:
        RET
act_tick:
        CMP in_tick,0
        JNE act_none
        LES BX,DWORD PTR tick_var
        MOV AL,ES:[BX]
        CMP AL,last_countdown
        JBE at_1
        MOV last_countdown,AL
        MOV AX,EV_WAIT
        CALL event
        CALL do_call
at_1:   MOV idle_count,0
        MOV idle_fired,0
        CALL tick
        LES BX,DWORD PTR tick_var
        MOV AL,ES:[BX]
        MOV last_countdown,AL
        RET
act_input:
        CMP in_tick,0
        JNE act_none
        INC idle_count
        TEST idle_count,15
        JNZ act_none
        MOV AX,idle_count
        CMP AX,idle_limit
        JB ai_2
        CMP idle_fired,0
        JNE ai_2
        MOV AX,q_head
        CMP AX,q_tail
        JNE ai_2
        CMP q_wait,0
        JNE ai_2
        MOV idle_fired,1
        MOV AX,EV_IDLE
        CALL event
        CALL do_call
ai_2:   CALL tick
        LES BX,DWORD PTR tick_var
        MOV AL,ES:[BX]
        MOV last_countdown,AL
        RET
act_entry:
        CMP in_tick,0
        JNE act_none
        MOV AL,EV_SITE
        MOV AH,[SI+4]
        OR AH,AH
        JNZ ae_1
        MOV AL,EV_PRES
ae_1:   JMP event
act_driver:
        MOV AX,f_ax
        CMP AH,2
        JE act_none
        MOV CX,AX
        MOV DX,f_bx
        MOV SI,f_cx
        MOV DI,f_dx
        MOV AX,EV_SND
        JMP event
act_trap:                               ; first byte of the program: a requested call has returned
        CMP call_active,0
        JE act_none
        MOV call_active,0
        MOV AX,f_ax
        MOV ret_regs,AX
        MOV AX,f_bx
        MOV ret_regs+2,AX
        MOV AX,f_cx
        MOV ret_regs+4,AX
        MOV AX,f_dx
        MOV ret_regs+6,AX
        MOV AX,f_si
        MOV ret_regs+8,AX
        MOV AX,f_di
        MOV ret_regs+10,AX
        MOV AX,f_fl
        MOV ret_regs+12,AX
        MOV SP,call_sp
        POP BP
        MOV AX,EV_CALL
        JMP event                       ; returns to the caller of do_call

; ---- perform a requested call on the stack of the game
do_call PROC NEAR
        CMP call_req,0
        JE act_none
        MOV call_req,0
        MOV call_active,1
        PUSH BP
        MOV call_sp,SP
        CMP call_mode,0
        JE dc_near
        MOV CX,call_nargs
        JCXZ dc_far
        MOV BX,CX
        SHL BX,1
dc_arg: SUB BX,2
        PUSH call_args[BX]
        LOOP dc_arg
dc_far: PUSH load_seg
dc_near:
        PUSH 0
        PUSHF
        POP AX
        OR AX,200H
        AND AX,0FBFEH                   ; no carry, forward
        PUSH AX
        PUSH call_to+2
        PUSH call_to
        MOV AX,call_regs
        MOV BX,call_regs+2
        MOV CX,call_regs+4
        MOV DX,call_regs+6
        MOV SI,call_regs+8
        MOV DI,call_regs+10
        MOV BP,call_regs+12
        MOV ES,call_regs+14
        MOV DS,call_regs+16
        IRET
do_call ENDP

; ---- INT 1: write the INT 3 again after the single step
int1h   PROC FAR
        FRAME
        AND WORD PTR f_fl,0FEFFH
        MOV SI,rearm
        OR SI,SI
        JZ i1_out
        MOV rearm,0
        CALL arm
i1_out: UNFRAME
        IRET
int1h   ENDP

; ---- SI = site: keep the byte there and write INT 3
arm     PROC NEAR
        MOV AX,[SI]
        MOV DI,AX
        AND DI,15
        SHR AX,4
        MOV DH,[SI+2]
        SHL DH,4
        OR AH,DH
        MOV ES,AX
        MOV AL,ES:[DI]
        CMP AL,0CCH
        JE arm_1
        MOV [SI+5],AL
        MOV BYTE PTR ES:[DI],0CCH
arm_1:  RET
arm     ENDP

; ---- INT 33h
int33h  PROC FAR
        CMP AX,3
        JNE m_other
        MOV BL,CS:mouse_b
        XOR BH,BH
        MOV CX,CS:mouse_x
        SHL CX,1
        MOV DX,CS:mouse_y
        IRET
m_other:
        OR AX,AX
        JNZ m_out
        MOV AX,0FFFFH
        MOV BX,2
m_out:  IRET
int33h  ENDP

; ---- INT 0 and 6
crash   PROC FAR
        FRAME
        MOV AX,EV_CRSH
        OR stop_mask,1 SHL EV_CRSH
        MOV stop_count,1
        CALL event
        JMP $
crash   ENDP

IFDEF FAULT
; ---- BP = frame, AH = function: BX = entry of faults whose turn it is, CF = 0; CF = 1 none
find_fault PROC NEAR
        MOV BX,OFFSET faults
ff_1:   CMP [BX],AH
        JNE ff_no
        CMP DWORD PTR [BX+8],0
        JE ff_due
        MOV SI,f_dx                     ; last four letters before the extension
        MOV ES,f_ds
ff_n:   CMP BYTE PTR ES:[SI],0
        LEA SI,[SI+1]
        JNE ff_n
        MOV ECX,ES:[SI-9]
        CMP ECX,[BX+8]
        JNE ff_no
ff_due: CMP WORD PTR [BX+2],0
        JE ff_now
        DEC WORD PTR [BX+2]
        JMP ff_no
ff_now: CMP WORD PTR [BX+4],0
        JE ff_no
        CMP WORD PTR [BX+4],0FFFFH
        JE ff_yes
        DEC WORD PTR [BX+4]
ff_yes: CLC
        RET
ff_no:  ADD BX,16
        CMP BX,OFFSET faults + 8*16
        JB ff_1
        STC
        RET
find_fault ENDP

; ---- INT 13h: the game only resets the drive
int13h  PROC FAR
        FRAME
        MOV AH,13H
        AND WORD PTR f_fl,0FFFEH
        MOV CX,f_ax
        MOV BYTE PTR f_ax+1,0
        CALL find_fault
        MOV AX,1300H+EV_DOS
        JC i13_l
        OR WORD PTR f_fl,1
        MOV DL,[BX+6]
        MOV BYTE PTR f_ax+1,DL
        OR AH,80H
i13_l:  MOV DX,f_dx
        XOR SI,SI
        MOV DI,SI
        CALL event
        UNFRAME
        IRET
int13h  ENDP
ENDIF

; ---- INT 21h: own memory allocation (same segments for every program), log of all calls
int21h  PROC FAR
IFDEF FAULT
        FRAME
        MOV AX,f_ax
        CALL find_fault
        JNC fl_hit
fl_go:  UNFRAME
        JMP fl_none
fl_hit: MOV AX,f_ax
        MOV dos_ax,AX
        MOV fault_mark,80H
        MOV DL,[BX+1]
        MOV AX,[BX+6]
        CMP DL,1
        JE fl_short
        CMP DL,2
        JE fl_free
        CMP DL,3
        JE fl_crit
fl_err: MOV f_ax,AX                     ; kind 0: error AX
        OR WORD PTR f_fl,1
        CMP BYTE PTR dos_ax+1,48H
        JNE d_l2
        CMP allocs,1                    ; no memory for the sound: the driver S00.BIN will not be used
        JB d_l2
        MOV driver_seg,0
        MOV sound_type,2
        JMP d_l2
fl_short:                               ; kind 1: not more than AX bytes
        MOV CX,f_cx
        CMP CX,AX
        JBE fl_s1
        MOV CX,AX
fl_s1:  MOV AX,f_ax
        MOV BX,f_bx
        MOV DX,f_dx
        MOV DS,f_ds
        PUSHF
        CALL DWORD PTR CS:old21
        PUSH CS
        POP DS
        MOV f_ax,AX
        AND WORD PTR f_fl,0FFFEH
        JMP d_l2
fl_free:                                ; kind 2: AX sectors of 512 bytes are free
        MOV f_bx,AX
        MOV WORD PTR f_ax,1
        MOV WORD PTR f_cx,512
        MOV WORD PTR f_dx,2880
        JMP d_l2
fl_crit:                                ; kind 3: critical error, drive not ready. Ignore = the call goes on
        PUSH BX
        XOR AX,AX
        MOV SI,AX
        MOV DI,2
        INT 24H
        CLD
        PUSH CS
        POP DS
        XOR AH,AH
        MOV CX,AX
        XOR DX,DX
        MOV SI,DX
        MOV DI,DX
        PUSH AX
        MOV AX,0A400H+EV_DOS
        CALL event
        POP AX
        POP BX
        MOV fault_mark,0
        OR AL,AL
        JZ fl_go
        MOV AX,[BX+6]
        JMP fl_err
fl_none:
ENDIF
IFDEF MULTI
        TEST CS:mul_flags,4
        JZ d_single
        CMP AH,4BH
        JE d_exec
        CMP AH,4CH
        JE d_child
        CMP AH,4AH
        JNE d_real
        CMP CS:exec_depth,0
        JNE d_real
        MOV BX,CS:mul_main              ; the main program gets the same size on both sides
        JMP d_real
d_single:
ENDIF
        CMP AH,48H
        JE d_alloc
        CMP AH,49H
        JE d_free
        CMP AH,4CH
        JE d_exit
IFDEF MULTI
d_real:
ENDIF
        MOV CS:dos_ax,AX
        PUSHF
        CALL DWORD PTR CS:old21
        FRAME
        JC d_carry                      ; result flag of DOS into the flags of the caller
        AND WORD PTR f_fl,0FFFEH
        JMP d_l2
d_carry:
        OR WORD PTR f_fl,1
        JMP d_l2
d_exit: FRAME
        MOV exit_code,AX
        MOV AH,4CH
        MOV AL,EV_EXIT
        OR stop_mask,1 SHL EV_EXIT
        MOV stop_count,1
        CALL event
        UNFRAME
        JMP DWORD PTR CS:old21
d_alloc:
        FRAME
        MOV dos_ax,AX
        MOV AX,arena_top
        MOV DX,AX
        ADD DX,BX
        INC DX
        CMP DX,arena_end
        JA d_full
        MOV arena_top,DX
        MOV f_ax,AX
        AND WORD PTR f_fl,0FFFEH
        INC allocs
        CMP allocs,2
        JNE d_l2
        CMP sound_type,2
        JAE d_l2
        MOV driver_seg,AX
        JMP d_l2
d_full: MOV AX,arena_end
        SUB AX,arena_top
        MOV f_bx,AX
        MOV WORD PTR f_ax,8
        OR WORD PTR f_fl,1
        JMP d_l2
d_free: FRAME
        MOV dos_ax,AX
        AND WORD PTR f_fl,0FFFEH
        JMP d_l2
d_l2:
IFDEF MULTI
        TEST mul_flags,4
        JZ d_nodrv
        MOV AX,dos_ax
        MOV BX,f_es
        CMP AH,49H
        JNE d_nofre
        CMP BX,driver_seg
        JNE d_nodrv
        MOV driver_seg,0
d_nofre:
        CMP AH,48H
        JNE d_nodrv
        TEST WORD PTR f_fl,1
        JNZ d_nodrv
        CMP exec_depth,0
        JNE d_nosav
        CMP WORD PTR f_bx,0F00H         ; the save block of LBOOT is the one to compare
        JNE d_nosav
        MOV AX,f_ax
        MOV arena_seg,AX
d_nosav:
        CMP WORD PTR f_bx,2F8H          ; size of the block for S00.BIN
        JNE d_nodrv
        CMP sound_type,2
        JAE d_nodrv
        MOV AX,f_ax
        MOV driver_seg,AX
d_nodrv:
ENDIF
        MOV idle_count,0
        MOV idle_fired,0
        MOV AX,dos_ax
        XOR SI,SI
        MOV DI,SI
        MOV DX,f_cx
        MOV CX,f_ax
        CMP AH,3CH
        JB d_put
        CMP AH,3DH
        JBE d_name
        CMP AH,41H
        JNE d_put
d_name: MOV BX,f_dx                     ; last four letters before the extension
        MOV ES,f_ds
d_n1:   MOV AL,ES:[BX]
        INC BX
        OR AL,AL
        JNZ d_n1
        MOV SI,ES:[BX-9]
        MOV DI,ES:[BX-7]
d_put:  MOV AX,dos_ax
IFDEF FAULT
        OR AH,fault_mark
        MOV fault_mark,0
ENDIF
        MOV AL,EV_DOS
        CALL event
        CMP driver_seg,0
        JE d_out
        CMP BYTE PTR dos_ax+1,3EH
        JNE d_out
        MOV AX,driver_seg               ; the driver file is in place now
        MOV BX,AX
        SHL AX,4
        SHR BH,4
        MOV SI,OFFSET driver_site
        MOV [SI],AX
        MOV [SI+2],BH
        MOV BYTE PTR [SI+3],5
        CALL arm
d_out:  UNFRAME
        IRET
int21h  ENDP

IFDEF MULTI
; ---- INT 10h: log of the calls of the program itself
int10h  PROC FAR
        PUSH BP
        MOV BP,SP
        CMP WORD PTR [BP+4],0A000H
        POP BP
        JAE v_out
        FRAME
        MOV DI,f_dx
        MOV AX,f_ax
        CMP AH,10H
        JNE v_log
        MOV CX,17                       ; palette functions: sum of the table instead of its address
        CMP AL,2
        JE v_sum
        MOV CX,f_cx
        MOV BX,CX
        SHL CX,1
        ADD CX,BX
        CMP AL,12H
        JNE v_log
v_sum:  MOV ES,f_es
        MOV BX,DI
        XOR DI,DI
        XOR AX,AX
v_next: MOV AL,ES:[BX]
        ROL DI,3
        ADD DI,AX
        INC BX
        LOOP v_next
v_log:  MOV AX,f_ax
        MOV CX,AX
        MOV DX,f_bx
        MOV SI,f_cx
        MOV AL,EV_VID
        CALL event
        UNFRAME
v_out:  JMP DWORD PTR CS:old10
int10h  ENDP

; ---- end of a program that the main program has started
d_child:
        CMP CS:exec_depth,0
        JE d_exit
        FRAME
        MOV CX,AX
        XOR DX,DX
        MOV SI,DX
        MOV DI,DX
        MOV AL,EV_DOS
        CALL event
        UNFRAME
        JMP DWORD PTR CS:old21

DOSC    MACRO
        PUSHF
        CALL DWORD PTR CS:old21
        ENDM

; ---- INT 21h AX=4B00h: load the program, set its sites (file NAME.SIT), start it; AX is 4B12h when it has ended
d_exec: FRAME
        MOV ES,f_ds
        MOV SI,f_dx
        XOR BX,BX
x_name: MOV AL,ES:[SI+BX]
        MOV child_name[BX],AL
        MOV sit_name[BX],AL
        INC BX
        OR AL,AL
        JNZ x_name
        MOV WORD PTR sit_name[BX-4],'IS'
        MOV BYTE PTR sit_name[BX-2],'T'
        MOV SI,WORD PTR child_name[BX-9]
        MOV DI,WORD PTR child_name[BX-7]
        MOV AX,4B00H+EV_EXEC
        XOR CX,CX
        MOV DX,CX
        CALL event
        MOV ex_ss,SS
        MOV ex_sp,SP
        MOV AX,load_seg
        MOV ex_load,AX
        MOV AX,CS
        MOV SS,AX
        MOV SP,OFFSET exec_stack
        MOV AX,3D00H
        MOV DX,OFFSET sit_name
        DOSC
        JC fail
        MOV BX,AX
        MOV AH,3FH
        MOV DX,OFFSET sit_head
        MOV CX,8
        DOSC
        MOV AH,3FH
        MOV DX,OFFSET sites
        MOV CX,128*8
        DOSC
        MOV AH,3EH
        DOSC
        PUSH CS
        POP ES
        MOV AX,4B01H
        MOV DX,OFFSET child_name
        MOV BX,OFFSET params
        DOSC
        PUSH CS
        POP DS
        JC x_failed
        CMP exec_depth,0
        JNE x_ended
        MOV exec_depth,1
        MOV AH,51H
        DOSC
        ADD BX,10H
        MOV load_seg,BX
        MOV AX,sit_head
        MOV site_count,AX
        MOV AX,sit_head+2
        MOV tick_var,AX
        MOV AX,sit_head+4
        CMP AX,0FFFFH                   ; absolute address in segment 0
        JNE x_rel
        XOR AX,AX
        XOR BX,BX
x_rel:  ADD AX,BX
        MOV tick_var+2,AX
        MOV last_countdown,0
        CALL place_sites
        JMP run_program
x_ended:
        CLI
        CLD
        MOV exec_depth,0
        MOV site_count,0
        MOV AX,ex_load
        MOV load_seg,AX
        MOV SS,ex_ss
        MOV SP,ex_sp
        MOV BP,SP
        ADD BP,16
        MOV WORD PTR f_ax,4B12H
        AND WORD PTR f_fl,0FFFEH
        MOV AX,4B00H+EV_EXEC
        MOV CX,1
        XOR DX,DX
        MOV SI,DX
        MOV DI,DX
        CALL event
        UNFRAME
        IRET
x_failed:                               ; no such program: the error goes to the caller
        MOV site_count,0
        MOV SS,ex_ss
        MOV SP,ex_sp
        MOV BP,SP
        ADD BP,16
        MOV f_ax,AX
        OR WORD PTR f_fl,1
        UNFRAME
        IRET

; ---- addresses of the sites relative to load_seg, and their INT 3
place_sites PROC NEAR
        MOV CX,site_count
        MOV SI,OFFSET sites
        MOV AX,load_seg
        MOV DX,AX
        SHL DX,4
        SHR AH,4
ps_1:   ADD [SI],DX
        ADC [SI+2],AH
        PUSH AX
        PUSH DX
        CALL arm
        POP DX
        POP AX
        ADD SI,8
        LOOP ps_1
        RET
place_sites ENDP
        DB 200H DUP (0)
exec_stack LABEL WORD
ENDIF

; ---- start
main:   CLI
        MOV SP,OFFSET stack_end
        STI
        CLD
        MOV BX,(OFFSET stack_end - start + 10FH) SHR 4
        MOV AH,4AH
        INT 21H
        MOV AX,3D00H
        MOV DX,OFFSET name_cfg
        INT 21H
        JC f1
        MOV BX,AX
        MOV AH,3FH
        MOV DX,OFFSET cb
        MOV CX,OFFSET cfg_end - OFFSET cb
        INT 21H
        MOV AH,3EH
        INT 21H
        JMP SHORT m1
f1:     JMP fail
m1:
IFDEF MULTI
        MOV AX,3D00H
        MOV DX,OFFSET name_mul
        INT 21H
        JC f1
        MOV BX,AX
        MOV AH,3FH
        MOV DX,OFFSET mul_flags
        MOV CX,MUL_BYTES
        INT 21H
        MOV AH,3EH
        INT 21H
ENDIF
        MOV AX,CS
        MOV params+4,AX
        MOV params+8,AX
        MOV params+12,AX
        MOV params+2,80H
        MOV BYTE PTR DS:[80H],0
        MOV BYTE PTR DS:[81H],0DH
        MOV AH,48H                      ; clear all free memory
        MOV BX,0FFFFH
        INT 21H
        MOV AH,48H
        INT 21H
        JC f1
        MOV DX,AX
        MOV ES,AX
        PUSH AX
m2:     MOV ES,DX
        XOR DI,DI
        XOR AX,AX
        MOV CX,8
        REP STOSW
        INC DX
        DEC BX
        JNZ m2
        POP ES
        MOV AH,49H
        INT 21H
        MOV AX,5801H                    ; arena at the top of memory
        MOV BX,2
        INT 21H
        MOV AH,48H
IFDEF MULTI
        MOV BX,mul_arena
ELSE
        MOV BX,1E10H
ENDIF
        INT 21H
        JC f1
        MOV arena_seg,AX
        MOV save_seg,AX
        ADD AX,0F00H
        MOV arena_top,AX
IFDEF MULTI
        SUB AX,0F00H
        ADD AX,mul_arena
ELSE
        ADD AX,1E10H-0F00H
ENDIF
        MOV arena_end,AX
        MOV AX,3D00H                    ; table of blocks for a coverage run, below the arena
        MOV DX,OFFSET name_cov
        INT 21H
        JC no_cov
        MOV SI,AX
        MOV AH,48H
        MOV BX,500H
        INT 21H
        JC f1
        MOV cov_seg,AX
        MOV BX,SI
        MOV DS,AX
        XOR DX,DX
        MOV CX,5000H
        MOV AH,3FH
        INT 21H
        MOV AX,DS:[0]
        PUSH CS
        POP DS
        MOV cov_count,AX
        MOV AH,3EH
        INT 21H
no_cov: MOV AX,5801H
        XOR BX,BX
IFDEF MULTI
        TEST mul_flags,4                ; the blocks of LBOOT and its programs go to the top, too: same places for all sizes of programs
        JZ no_top
        MOV BX,2
no_top:
ENDIF
        INT 21H
        CMP save_size,0
        JE m4
        MOV AX,3D00H
        MOV DX,OFFSET name_sav
        INT 21H
        JC f1
        MOV BX,AX
        MOV CX,save_size
        MOV DS,arena_seg
        XOR DX,DX
        MOV AH,3FH
        INT 21H
        PUSH CS
        POP DS
        MOV AH,3EH
        INT 21H
m4:     MOV BYTE PTR magic,'L'
        MOV BYTE PTR magic+1,'S'
        MOV BYTE PTR magic+3,'1'
        MOV BYTE PTR magic+2,'G'
        STI
m5:     CMP go,0
        JE m5
        XOR AX,AX
        MOV ES,AX
        MOV AX,WORD PTR video_type
        MOV ES:[4F0H],AX
        MOV AX,WORD PTR sound_type
        MOV ES:[4F2H],AX
        MOV AX,save_seg
        MOV ES:[4F4H],AX
        MOV WORD PTR ES:[4F6H],0
        MOV WORD PTR ES:[41AH],1EH      ; empty keyboard buffer
        MOV WORD PTR ES:[41CH],1EH
        MOV WORD PTR ES:[46CH],0
        MOV WORD PTR ES:[46EH],0
IFDEF MULTI
        MOV AX,mul_mode
        CMP AL,0FFH
        JE vm_done
        MOV BL,AL
        JMP vm_set
ENDIF
        MOV AL,video_type               ; INTRO.EXE has set the mode; type 8 sets 13h itself
        CMP AL,8
        JAE vm_done
        MOV BL,0DH
        CMP AL,4
        JAE vm_set
        MOV BL,4
        OR AL,AL
        JZ vm_set
        MOV BL,9
vm_set: MOV AH,0
        MOV AL,BL
        INT 10H
vm_done:
        PUSH CS
        POP ES
        MOV my_sp,SP
        MOV AX,4B01H
        MOV DX,OFFSET name_exe
        MOV BX,OFFSET params
        INT 21H
        PUSH CS
        POP DS
        JC fail
        CMP game_running,0
        JNE ended
        MOV AH,51H
        INT 21H
        MOV AX,BX
        ADD AX,10H
        MOV load_seg,AX
IFDEF MULTI
        TEST mul_flags,1
        JNZ tv_abs
ENDIF
        ADD tick_var+2,AX
IFDEF MULTI
tv_abs:
ENDIF
        CLI
        MOV AL,0FFH                     ; no hardware interrupts from now on
        OUT 21H,AL
        OUT 0A1H,AL
        MOV CX,site_count
        MOV SI,OFFSET sites
        MOV AX,load_seg
        MOV DX,AX
        SHL DX,4
        SHR AH,4
m6:     ADD [SI],DX
        ADC [SI+2],AH
        PUSH AX
        PUSH DX
        CALL arm
        POP DX
        POP AX
        ADD SI,8
        LOOP m6
        MOV CX,cov_count
        JCXZ cov_no
        MOV ES,load_seg
        MOV DS,cov_seg
        MOV SI,2
cov_put:
        LODSW
        MOV DI,AX
        MOV BYTE PTR ES:[DI],0CCH
        LOOP cov_put
        PUSH CS
        POP DS
cov_no: XOR AX,AX
        MOV ES,AX
        MOV AX,ES:[84H]
        MOV old21,AX
        MOV AX,ES:[86H]
        MOV old21+2,AX
        MOV AX,CS
        MOV WORD PTR ES:[0],OFFSET crash
        MOV ES:[2],AX
        MOV WORD PTR ES:[4],OFFSET int1h
        MOV ES:[6],AX
        MOV WORD PTR ES:[0CH],OFFSET int3h
        MOV ES:[0EH],AX
        MOV WORD PTR ES:[18H],OFFSET crash
        MOV ES:[1AH],AX
        MOV WORD PTR ES:[84H],OFFSET int21h
        MOV ES:[86H],AX
IFDEF MULTI
        MOV EAX,ES:[40H]
        MOV DWORD PTR old10,EAX
        MOV AX,CS
        MOV WORD PTR ES:[40H],OFFSET int10h
        MOV ES:[42H],AX
ENDIF
IFDEF FAULT
        MOV WORD PTR ES:[4CH],OFFSET int13h
        MOV ES:[4EH],AX
ENDIF
        MOV WORD PTR ES:[0CCH],OFFSET int33h
        MOV ES:[0CEH],AX
        MOV game_running,1
IFDEF MULTI
run_program:
ENDIF
        MOV AX,load_seg
        SUB AX,10H
        MOV ES,AX
        MOV SS,init_ss
        MOV SP,init_sp
        ADD SP,2
        PUSH 202H
        PUSH init_cs
        PUSH init_ip
        MOV DS,AX
        XOR AX,AX
        MOV BX,AX
        MOV CX,AX
        MOV DX,AX
        MOV SI,AX
        MOV DI,AX
        MOV BP,AX
        IRET
ended:  JMP $
fail:   PUSH CS
        POP DS
        MOV exit_code,AX
        MOV magic,'F'
        MOV magic+1,'A'
        MOV magic+2,'I'
        MOV magic+3,'L'
        JMP $
        DB 200H DUP (0)
stack_end LABEL BYTE
CODE    ENDS
        END start
