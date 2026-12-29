/* Pointer position and keyboard */
#include "program.h"

/* A button that goes down is latched as a click until the program clears it */
static void near update_button(bool8 pressed)
{
    uint8_t state = button_state;

    if (state & BUTTON_NEW_CLICK) return;
    if (!pressed) button_state = 0;
    else button_state = state & BUTTON_HELD ? BUTTON_HELD : BUTTON_HELD | BUTTON_NEW_CLICK;
}

static void near read_mouse(void)
{
    Registers r;

    r.ax = MOUSE_GET_STATE;
    r.bx = r.cx = r.dx = r.si = r.di = r.bp = 0;
    r.ds = r.es = PARAGRAPH(SEG_DATA);
    call_interrupt(INT_MOUSE, &r);
    r.cx >>= 1;
    pointer_x = r.cx < POINTER_MAX_X ? r.cx : POINTER_MAX_X;
    pointer_y = r.dx < POINTER_MAX_Y ? r.dx : POINTER_MAX_Y;
    update_button((r.bx & 3) != 0);
}

/* Moves the pointer by the keys held down, faster after 12, 24 and 36 frames in the same direction */
static void near move_pointer_by_keys(void)
{
    DirectionKeys keys = held_direction_keys.now, previous = held_direction_keys.previous;
    uint8_t step = POINTER_MIN_STEP, frames = 0, bits;
    uint16_t x, y;

    if (keys != 0) {
        if (keys == previous) {
            step = LOW(pointer_speed);
            frames = HIGH(pointer_speed) + 1;
            if (frames >= POINTER_SPEEDUP_FRAMES) {
                frames = 0;
                if (step < POINTER_MAX_STEP) step++;
            }
        }
        bits = keys;
        if (keys & DIR_FIRE_KP5) bits |= DIR_FIRE_CTRL;
        x = pointer_x;
        y = pointer_y;
        if (bits & DIR_UP) y = y < step ? 0 : y - step;
        if ((bits & DIR_DOWN) && (uint16_t)(y + step) < POINTER_MAX_Y) y += step;
        if (bits & DIR_LEFT) x = x < step ? x - step + POINTER_MAX_X : x - step;
        /* original bug: the loop goes on with the bits of the fire keys, so the pointer moves right two or three times as fast
           while Ctrl or 5 is held */
        for (bits >>= 3; bits & 1; bits >>= 1) {
            x += step;
            if (x >= POINTER_MAX_X) {
                x -= POINTER_MAX_X;
                break;
            }
        }
        pointer_x = x;
        pointer_y = y;
    }
    pointer_speed = WORD(frames, step);
    held_direction_keys.now = keys;
    held_direction_keys.previous = keys;
    update_button((keys & (DIR_FIRE_CTRL | DIR_FIRE_KP5)) != 0);
}

/* 0bc8 */
void update_pointer(void)
{
    if (locator_type != LOCATOR_KEYBOARD) read_mouse();
    else move_pointer_by_keys();
}

/* 0cd2 INT 9: the last key pressed, and the state of the keys that move the pointer. Those give KEY_NONE, also when released */
void interrupt far keyboard_isr(void)
{
    uint8_t code = inportb(PORT_KBD_DATA);
    uint8_t control, bit, i;

    if (code < KBD_EXTENDED_PREFIX && code != KEY_LSHIFT) {
        if (!(code & SIGN_BIT)) last_scancode = code;
        for (i = 0, bit = DIR_FIRE_KP5; bit != 0; i++, bit >>= 1)
            if (pointer_key_scancodes[i] == (code & SCANCODE_MASK)) {
                last_scancode = KEY_NONE;
                if (code & SIGN_BIT) held_direction_keys.now &= ~bit;
                else held_direction_keys.now |= bit;
                break;
            }
    }
    control = inportb(PORT_KBD_CONTROL);
    outportb(PORT_KBD_CONTROL, control | KBD_ACK_BIT);
    outportb(PORT_KBD_CONTROL, control);
    outportb(PORT_PIC_COMMAND, PIC_EOI);
}
