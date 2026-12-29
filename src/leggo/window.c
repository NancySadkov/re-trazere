/* Windows with a carved border: random 16 pixel wide pieces along the edges and a corner that is mirrored three times.
   Drawn into the back buffer. */
#include "leg.h"

static void draw_edge_piece(handler blitter, uint8_t y, uint16_t x, uint8_t rows, uint8_t *image)
{
    switch (blitter) {
    case BLIT3_ENTRY:          blit3(y, x, 1, rows, image); break;
    case BLIT3_FLIP_V_ENTRY:   blit3_flip_v(y, x, 1, rows, image); break;
    case BLIT3_MIRROR_H_ENTRY: blit3_mirror_h(y, x, 1, rows, image); break;
    }
}

/* Number of a random border piece that is not the last one again */
static uint8_t pick_window_piece(uint8_t last_piece)
{
    uint8_t piece;

    do
        piece = random_byte() & WINDOW_PIECE_MASK;
    while (piece == last_piece);
    return piece;
}

/* 092d Window with a random carved border in the usual colours */
void draw_ornate_window(uint16_t x, uint8_t y, uint16_t width, uint16_t height)
{
    draw_ornate_window_with_palette(x, y, width, height, &window_palette);
}

/* 0930 The same with other colours; the inside gets colour 3 of the map */
void draw_ornate_window_with_palette(uint16_t x, uint8_t y, uint16_t width, uint16_t height, ColourMap *colour_map)
{
    uint8_t inside_height = LOW(height) - WINDOW_BORDER;
    uint16_t edge_width = width - WINDOW_CORNER_WIDTH;

    fill_rect(x + WINDOW_INSIDE_X, y + WINDOW_BORDER, width, height - WINDOW_BORDER, colour_map->colours[3]);
    set_colour_map(colour_map);
    draw_horizontal_window_edge(x + WINDOW_CORNER_WIDTH, y, edge_width, 0, BLIT3_ENTRY);
    draw_horizontal_window_edge(x + WINDOW_CORNER_WIDTH, y + LOW(height), edge_width, 0, BLIT3_FLIP_V_ENTRY);
    draw_vertical_window_edge(x, y + WINDOW_BORDER, inside_height, HIGH(height), BLIT3_ENTRY);
    draw_vertical_window_edge(x + width, y + WINDOW_BORDER, inside_height, HIGH(height), BLIT3_MIRROR_H_ENTRY);
    blit3_four_way_mirror(width, y, LOW(height), x, 1, HIGH(WINDOW_CORNER_DIMS), window_corner_image);
}

/* 09c2 Random 16x16 pieces downwards, never the same twice in a row; the last one is cut off */
void draw_vertical_window_edge(uint16_t x, uint8_t y, uint8_t height, uint8_t last_piece, handler blitter)
{
    int16_t rows_left;

    for (rows_left = height; rows_left > 0; rows_left -= WINDOW_PIECE_SIZE) {
        last_piece = pick_window_piece(last_piece);
        draw_edge_piece(blitter, y, x, rows_left < WINDOW_PIECE_SIZE ? rows_left : WINDOW_PIECE_SIZE,
                        window_edge_v_images + last_piece * WINDOW_EDGE_V_BYTES);
        y += WINDOW_PIECE_SIZE;
    }
}

/* 0a01 Random 16x7 pieces to the right, never the same twice in a row */
void draw_horizontal_window_edge(uint16_t x, uint8_t y, uint16_t width, uint8_t last_piece, handler blitter)
{
    if (width == 0)
        return;
    for (;;) {
        last_piece = pick_window_piece(last_piece);
        draw_edge_piece(blitter, y, x, HIGH(WINDOW_CORNER_DIMS), window_edge_h_images + last_piece * WINDOW_EDGE_H_BYTES);
        if (width <= WINDOW_PIECE_SIZE)
            return;
        x += WINDOW_PIECE_SIZE;
        width -= WINDOW_PIECE_SIZE;
    }
}
