/* Loading of files, scenes of towns, and the PAC decompressor */
#include "leg.h"

/* c82b Opens a file for reading */
DosOpenResult dos_open_read(char *name)
{
    DosOpenResult result;
    DosResult file = dos_open(name);

    result.handle = file.value;
    result.failed = file.failed;
    return result;
}

/* c833 Reads up to byte_count bytes; returns true on error */
bool8 dos_read_file(uint16_t handle, uint16_t byte_count, uint8_t far *buffer)
{
    return dos_read(handle, byte_count, buffer).failed;
}

/* c838 Closes a file; returns true on error */
bool8 dos_close_file(uint16_t handle)
{
    return dos_close(handle).failed;
}

/* c840 Loads a file into save_block_segment */
bool8 load_file_to_scene_buffer(char *name, Offset dest_offset)
{
    return load_file(name, FARPTR(uint8_t, save_block_segment, dest_offset));
}

/* c84c Loads a file into the back buffer, which serves as scratch memory */
bool8 load_file_to_screen_buffer(char *name)
{
    return load_file_to_segment(SEG_BACK_BUFFER, name);
}

/* c84f Loads a file to the start of a segment */
bool8 load_file_to_segment(Segment dest_segment, char *name)
{
    return load_file(name, FARPTR(uint8_t, dest_segment, 0));
}

/* One attempt to read a file; true on error */
static bool8 try_load_file(char *name, uint8_t far *dest)
{
    DosOpenResult file = dos_open_read(name);
    bool8 read_failed;

    if (file.failed) return true;
    read_failed = dos_read_file(file.handle, FRAME_BYTES, dest);
    return dos_close_file(file.handle) || read_failed;
}

/* c853 Loads a file of at most 32000 bytes. Shows a message and tries again until it succeeds, so the result is always false.
   Bug of the original, not kept: after a read or close error DS stays on the stack (PUSH DS at c873), so when the next try succeeds
   the RET jumps to the offset that DS holds and runs whatever is there */
bool8 load_file(char *name, uint8_t far *dest)
{
    uint16_t i;

    for (;;) {
        for (i = OPEN_DELAY_LOOPS; i != 0; i--) ;
        load_name_segment = SEG_DATA;
        load_name_offset = DATA_OFFSET(name);
        load_dest_segment = POINTER_SEGMENT(dest);
        load_dest_offset = POINTER_OFFSET(dest);
        if (!try_load_file(name, dest)) return false;
        reset_disk_drive();
        show_window_on_blank((TextWindow *)txt_error_loading);
        clear_back_buffer();
        present_full_screen();
    }
}

/* c8c6 Scene of a meeting with an Evil army */
bool8 load_enemy_banner_scene(void)
{
    loaded_town_pages[0] = SCENE_ENEMY_BANNER;
    loaded_town_pages[1] = SCENE_NOT_LOADED;
    loaded_town_pages[2] = SCENE_NOT_LOADED;
    return load_scene_slot_zero(SCENE_ENEMY_BANNER).failed;
}

/* c8d7 Loads a scene to the first slot */
LoadedScene load_scene_slot_zero(uint8_t scene_file)
{
    return load_scene_file(scene_file, 0);
}

/* c8da Loads PACS\Ann.PAC to an offset in save_block_segment; returns the offset of the next slot */
LoadedScene load_scene_file(uint8_t scene_file, Offset dest_offset)
{
    LoadedScene result;

    *(uint16_t *)&name_scene_pac[6] = byte_to_hex(scene_file).text;
    result.failed = load_file_to_scene_buffer(name_scene_pac, dest_offset);
    result.next_offset = result.failed ? dest_offset : dest_offset + SCENE_SLOT_BYTES;
    return result;
}

/* c8f8 Loads the scene of the current site and those of its shops; The King has a second scene instead */
bool8 load_site_scenes(void)
{
    LoadedScene loaded;
    SceneByte *shop;
    SceneByte scene = site_type[current_site] & SCENE_MASK;
    int16_t slot;

    loaded_town_pages[0] = scene;
    loaded = load_scene_slot_zero(scene);
    if (loaded.failed) return true;
    if (loaded_town_pages[0] == SCENE_KING) {
        loaded_town_pages[1] = SCENE_KING_AUDIENCE;
        return load_scene_file(SCENE_KING_AUDIENCE, loaded.next_offset).failed;
    }
    for (slot = 1; slot <= SCENE_SLOTS_AFTER_SITE; slot++)
        loaded_town_pages[slot] = SCENE_NOT_LOADED;
    shop = site_shops[current_site].shop;
    for (slot = 1; slot <= SCENE_SLOTS_AFTER_SITE; slot++) {
        scene = *shop++;
        if (scene & SIGN_BIT) break;
        loaded_town_pages[slot] = scene;
        loaded = load_scene_file(scene, loaded.next_offset);
        if (loaded.failed) return true;
    }
    return false;
}

/* c95e Loads a packed file by way of the back buffer */
void load_packed_file(char *name, uint8_t far *dest)
{
    load_file_to_screen_buffer(name);
    unpack_from_screen_buffer(dest);
}

/* c96f Unpacks data from save_block_segment */
void unpack_from_scene_buffer(Offset packed_offset, uint8_t far *dest)
{
    unpack_pac(FARPTR(uint8_t, save_block_segment, packed_offset), dest);
}

/* c976 Unpacks data from the start of the back buffer */
void unpack_from_screen_buffer(uint8_t far *dest)
{
    unpack_pac(FARPTR(uint8_t, SEG_BACK_BUFFER, 0), dest);
}

/* Writes a symbol: a plain byte, or the two symbols of a pair with a number up to pair_limit,
   whose parts may only use pairs with lower numbers. Returns the next address. */
static uint8_t far *near expand_symbol(uint8_t symbol, int16_t pair_limit, uint8_t far *dest)
{
    uint8_t entry;

    while (pair_limit >= 0) {
        entry = unpac_lookup[symbol];
        if (entry == 0) break;                          /* no code of a pair */
        if (entry != PAC_LOOKUP_SEARCH) {
            entry &= WITHOUT_SIGN_BIT;                              /* code of just one pair */
            if (entry > pair_limit) break;
            pair_limit = entry;
        }
        else {
            while (pair_limit >= 0 && unpac_key[pair_limit] != symbol) pair_limit--;
            if (pair_limit < 0) break;
        }
        dest = expand_symbol(unpac_first[pair_limit], pair_limit - 1, dest);
        symbol = unpac_second[pair_limit];
        pair_limit--;
    }
    *dest++ = symbol;
    return dest;
}

/* c97d Unpacks a PAC file: blocks of substituted byte pairs. Big-endian words: last pair number (bit 15 = another block
   follows) and data length - 1; then the codes, second and first bytes of the pairs, then the data */
void unpack_pac(uint8_t far *packed, uint8_t far *dest)
{
    uint8_t far *source = packed;
    uint16_t header, bytes_left;
    int16_t last_pair, i;
    uint8_t symbol;

    do {
        header = WORD(source[0], source[1]);
        bytes_left = WORD(source[2], source[3]) + 1;
        source += 4;
        last_pair = header & PAC_PAIR_COUNT_MASK;
        build_pac_lookup(last_pair, source);
        for (i = 0; i <= last_pair; i++) unpac_key[i] = *source++;
        for (i = 0; i <= last_pair; i++) unpac_second[i] = *source++;
        for (i = 0; i <= last_pair; i++) unpac_first[i] = *source++;
        do {
            symbol = *source++;
            if (unpac_lookup[symbol] == 0) *dest++ = symbol;
            else dest = expand_symbol(symbol, last_pair, dest);
        } while (--bytes_left != 0);
    } while (header & SIGN_BIT_WORD);
}

/* c9c5 Expands one byte of the packed data; returns the next address */
uint8_t far *expand_pac_byte(uint16_t symbol, uint16_t last_pair, uint8_t far *dest)
{
    return expand_symbol(LOW(symbol), last_pair, dest);
}

/* c9e8 Expands a part of the pair number pair_limit; returns the next address */
uint8_t far *expand_pac_symbol(uint16_t symbol, uint16_t pair_limit, uint8_t far *dest)
{
    return expand_symbol(LOW(symbol), pair_limit - 1, dest);
}

/* c9fa Table for quick decisions: 0 plain byte, 80h + n code of pair n only, ff search (used twice, or pair number above 7fh) */
void build_pac_lookup(uint16_t last_code, uint8_t far *codes)
{
    int16_t i;
    uint8_t code;

    for (i = 0; i < 2 * PAC_LOOKUP_WORDS; i++) unpac_lookup[i] = 0;
    for (i = last_code; i >= 0; i--) {
        code = codes[i];
        if (unpac_lookup[code] == 0 && !(i & PAC_LOOKUP_PAIR))
            unpac_lookup[code] = PAC_LOOKUP_PAIR | i;
        else
            unpac_lookup[code] = PAC_LOOKUP_SEARCH;
    }
}
