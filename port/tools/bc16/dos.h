#define far
#define near
#define interrupt
#define _seg
#define __msp__ 1
void *MK_FP(unsigned s, unsigned o);
unsigned FP_SEG(void *p); 
unsigned *fp_off(void *p);
#define FP_OFF(p) (*fp_off((void*)(p)))
extern unsigned _AX,_BX,_CX,_DX,_SI,_DI,_BP,_SP,_ES,_DS,_SS,_CS,_FLAGS; extern unsigned char _AL,_AH,_BL,_BH,_CL,_CH,_DL,_DH;
void outportb(int,unsigned char); void outport(int,int); unsigned char inportb(int); int inport(int); void disable(void); void enable(void); void movedata(unsigned,unsigned,unsigned,unsigned,unsigned);
#define _es
void geninterrupt(int);
