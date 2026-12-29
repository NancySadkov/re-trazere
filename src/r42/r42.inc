; Opcodes of the music and effect streams, see r42.h
OP_NEXT_PATTERN         EQU 080h
OP_SLIDE_UP             EQU 081h
OP_SLIDE_DOWN           EQU 082h
OP_SET_RELEASE          EQU 083h
OP_ARPEGGIO_OFF         EQU 084h
OP_PITCH_SLIDE          EQU 085h
OP_DETUNE               EQU 086h
OP_DETUNE_OFF           EQU 087h
OP_VIBRATO              EQU 088h
OP_VIBRATO_OFF          EQU 089h
OP_NOISE_OFF            EQU 08Ah
OP_NOISE_PARAMS         EQU 08Bh
OP_NOISE_PARAMS_ALT     EQU 08Ch
OP_TIE                  EQU 08Dh
OP_REST                 EQU 08Eh
OP_TRANSPOSE            EQU 08Fh
OP_STOP_ALL             EQU 090h
OP_JUMP_ORDER           EQU 091h
OP_END_SFX              EQU 092h
OP_SET_MARKER           EQU 096h
OP_SET_TEMPO            EQU 097h
OP_JUMP                 EQU 098h
OP_REQUEST_SONG         EQU 099h
OP_ARPEGGIO             EQU 0A0h
OP_VOLUME               EQU 0B0h
OP_INSTRUMENT           EQU 0C0h
OP_NOTE_LENGTH          EQU 0E0h

; The file order.inc is written by scripts/build_driver.py: all segments in the order of modules.txt
        INCLUDE order.inc
