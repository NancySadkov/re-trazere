/* A test for a device at port 25Dh. Nobody calls it, and the program does not tell which device it is. */
#include "setup.h"

#define PORT_DELAY 0x2e8                /* read only for the delay */
#define PORT_25D 0x25d
#define PUSHF 0x9c
#define POPF 0x9d

uint8_t read_port_delayed(int16_t port)
{
    uint8_t value;

    __emit__(PUSHF);
    disable();
    inportb(PORT_DELAY);
    value = inportb(port);
    __emit__(POPF);
    return value;
}

/* 0, 1 or 2 by the bits 2 and 3 */
int16_t read_port_25d_status(void)
{
    static int16_t status_by_bits[4] = { 0, 1, 2, 0 };
    uint8_t value;

    value = read_port_delayed(PORT_25D);
    return status_by_bits[(value >> 2) & 3];
}

int16_t is_port_25d_absent(void)
{
    return read_port_25d_status() != 1 ? 1 : 0;
}
