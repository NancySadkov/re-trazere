/* LBOOT data: main data segment: names of the programs and files.
   The order and sizes give every variable its original offset. */
#include "program.h"

uint8_t exec_param_block[8] = {0};  /* 0000 EXEC parameter block, zero. */
char fname_legpic[11] = "LEGPIC.EXE";  /* 0008 "LEGPIC.EXE" */
char fname_select[11] = "SELECT.EXE";  /* 0013 "SELECT.EXE" */
char fname_leggo[10] = "LEGGO.EXE";  /* 001e "LEGGO.EXE" */
char fname_sound_driver[13] = "PACS\134S00.BIN";  /* 0028 "PACS\S00.BIN" */
char fname_music_bank[13] = "PACS\134R02.BIN";  /* 0035 "PACS\R02.BIN" - char at 003B is patched to 0/4/8. */
