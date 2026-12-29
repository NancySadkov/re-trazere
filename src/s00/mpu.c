/* The MPU-401, the MIDI interface of the Roland. */
#include "s00.h"

/* 2f0f, also in 2eae and 2ee2: waits until the interface takes a byte */
static bool8 mpu_wait_ready(void)
{
    register uint16_t polls;

    for (polls = MPU_READY_POLLS; polls != 0; polls--) if (!(inportb(PORT_MPU_COMMAND) & MPU_WRITE_BUSY)) return OK;
    return FAILED;
}

/* 2efc, also in 2eae: waits for a byte from the interface; 0 = none came */
static uint8_t mpu_read(uint16_t polls)
{
    for (; polls != 0; polls--) if (!(inportb(PORT_MPU_COMMAND) & MPU_NO_DATA)) return inportb(PORT_MPU_DATA);
    return 0;
}

/* 2eae FAILED = no acknowledgement */
bool8 mpu_send_command(uint8_t command)
{
    uint16_t flags;
    bool8 result;

    if (mpu_wait_ready()) return FAILED;
    flags = _FLAGS;
    disable();
    outportb(PORT_MPU_COMMAND, command);
    result = mpu_read(MPU_ACK_POLLS) != MPU_ACK;
    _FLAGS = flags;
    return result;
}

/* 2ee2 Original bug: a byte for which the interface is not ready in time is lost */
void mpu_send_byte(uint8_t value)
{
    if (mpu_wait_ready() == OK) outportb(PORT_MPU_DATA, value);
}

/* 2ac4 */
bool8 mpu_reset(void)
{
    mpu_read(MPU_READY_POLLS);
    return mpu_wait_ready() || mpu_send_command(MPU_RESET) || mpu_send_command(MPU_CLEAR_PLAY_MAP);
}
