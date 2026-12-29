/* The type of the machine, by the BIOS. Assembly in the original */
#include "setup.h"

#define ROM_SEARCH_LENGTH 0x100
#define ROM_SEGMENT 0xf000
#define ROM_MODEL 0xfffe                /* model byte of the BIOS */
#define MODEL_PC 0xff
#define MODEL_XT 0xfe
#define MODEL_PCJR 0xfd
#define MODEL_AT 0xfc
#define TANDY_1000_MARK 0x21            /* first byte of ROM_TOP_16K, twice in ROM_TOP_32K */
#define ROM_TOP_32K 0xf800              /* segments where the ROMs of these machines start */
#define ROM_TOP_16K 0xfc00
#define ROM_TOP_8K 0xfe00
#define ROM_1400LT_NAME 0xfc30          /* the name of the Tandy 1400 LT follows here */
#define TANDY_BIOS_FUNCTION 0x7000
#define INT_SYSTEM 0x15

/* Is the text in the first 256 bytes of a segment? Original bug: the character after a partial match is not compared with the first letter */
static int16_t find_rom_string(uint16_t segment, char *text)
{
    char far *rom = MK_FP(segment, 0);
    char *p = text;
    uint16_t count;

    for (count = ROM_SEARCH_LENGTH; count != 0; count--) {
        if (*p == 0) return 1;
        if (*p == *rom++) p++;
        else p = text;
    }
    return 0;
}

/* MACHINE_ */
int16_t identify_machine(void)
{
    union REGS regs;

    switch (*(uint8_t far *)MK_FP(ROM_SEGMENT, ROM_MODEL)) {
    case MODEL_PC:                                          /* PC, or Tandy */
        if (*(uint8_t far *)MK_FP(ROM_TOP_16K, 0) != TANDY_1000_MARK)
            return find_rom_string(ROM_1400LT_NAME, "1400 LT") ? MACHINE_TANDY_1400LT : MACHINE_PC;
        regs.x.ax = TANDY_BIOS_FUNCTION;
        regs.h.bl = 0;
        int86(INT_SYSTEM, &regs, &regs);
        if (!(regs.x.cflag & 1)) return MACHINE_TANDY_1000_INT15;
        if (*(uint16_t far *)MK_FP(ROM_TOP_32K, 0) == (TANDY_1000_MARK << 8 | TANDY_1000_MARK)) return MACHINE_TANDY_1000_F800;
        return find_rom_string(ROM_TOP_16K, "01.02.00") ? MACHINE_TANDY_1000_010200 : MACHINE_TANDY_1000;
    case MODEL_XT:
        return find_rom_string(ROM_TOP_16K, "Tandon") ? MACHINE_TANDON : MACHINE_XT;
    case MODEL_PCJR:
        return MACHINE_PCJR;
    case MODEL_AT:
        return find_rom_string(ROM_TOP_8K, "Tandy") ? MACHINE_TANDY_AT : MACHINE_AT;
    }
    return find_rom_string(ROM_TOP_16K, "Tandy") ? MACHINE_TANDY_OTHER : MACHINE_UNKNOWN;
}
