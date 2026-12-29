/* What the parts of the emulated PC need from each other */
#pragma once
#include "pc.h"

namespace pc {

/* memory.cpp */
extern uint16_t free_bottom, free_top;
bool allocate_block(uint16_t paragraphs, uint16_t *segment, uint16_t *largest);
bool free_block(uint16_t segment);
void note_block(uint16_t segment, uint16_t paragraphs);
void forget_blocks(const Program *owner);
void load_program(const Program *p);
inline uint16_t load_segment(const Program *p) { return (uint16_t)((storage + p->base - memory) >> 4); }

/* video.cpp */
extern uint8_t vga[0x40000];                                /* four planes, their bytes side by side */
extern uint8_t dac[256 * 3];
extern bool screen_changed;
extern int video_mode;
void set_video_mode(int mode);
void video_interrupt(Registers *r);
void video_out(uint16_t port, uint8_t value);
uint8_t video_in(uint16_t port);
void render(uint32_t *pixels);                              /* 320 x 200 */
extern uint8_t attribute[17];

/* clock.cpp */
extern bool in_interrupt;
void key_code(uint8_t code);                                /* keyboard interrupt */
extern int mouse_x, mouse_y, mouse_buttons;
void timer_interrupt();
uint32_t timer_divisor();

/* sound.cpp */
void sound_out(uint16_t port, uint8_t value);
uint8_t sound_in(uint16_t port);
void sound_tick();                                          /* after each timer interrupt: the samples until the next one */
void sound_reset();

/* dos.cpp */
extern char game_directory[1024];
void dos_interrupt(Registers *r);
void close_files();
void prepare_memory();
bool file_exists(const char *name);
int run_program(const Program *p);                          /* returns the exit code */
int run_game();                                             /* TRAZERE.BAT */

/* host.cpp */
void host_poll();                                           /* window events, picture */
uint64_t host_time();                                       /* nanoseconds */
void host_sleep_until(uint64_t time);
void host_audio(const int16_t *samples, int count);         /* pairs left, right */
bool mt32_ready(const char *folder);                        /* finds the ROMs, or an MT-32 on a MIDI output */
void host_error(const char *text);

#ifdef HARNESS
/* harness.cpp: the test interface; every function returns at once when no test is running */
namespace harness {
extern bool active;
void look(const void *variable);
void frame(const char *function);
void dos_before(Registers *r, bool *handled);
void dos_after(uint16_t ax, Registers *r);
void video_call(const Registers *r);
void disk_call(Registers *r);
void driver_call(const void *routine, const Registers *r);
extern bool direct;                                         /* harness.dll: single functions are called, a script is the machine */
uint8_t port_in(uint16_t port);
void port_out(uint16_t port, uint16_t value, int bytes);
bool interrupt(int number, Registers *r);
[[noreturn]] void halt(int reason);
bool sound_card(int type);                                  /* 0 AdLib, 1 Roland */
void execute(const char *name, int stage);
int main(int argc, char **argv);
}
#endif

}
