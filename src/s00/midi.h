/* For the modules that work on a playing song. It is not a parameter but stays in register SI (in the original BP); all functions preserve SI.
   Bytes of the song are read with BX = position, which read_song_byte leaves unchanged (and CX). */
#include "s00.h"

#define song DATA_PTR(SongSlot, _SI)
#define SELECT_SONG(slot) (_SI = DATA_OFFSET(song_slot_ptrs[slot]))
#ifndef WITH_BX                         /* the Windows build has its own: two of them in one expression must not mix */
#define WITH_BX(value, call) (_BX = (value), call)
#endif
#define READ_SONG_BYTE(position) WITH_BX(position, read_song_byte())
#define READ_SONG_WORD(position) WITH_BX(position, read_song_word())
