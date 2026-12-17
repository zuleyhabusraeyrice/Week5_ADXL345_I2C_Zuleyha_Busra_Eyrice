#include "NuMicro.h"
#include "mock.h"
#include <string.h>

I2C_T bus;
MockSys pins;
unsigned bus_hz;
MockDevice dev;
static unsigned reg;

void mock_reset(void)
{
    memset(&dev, 0, sizeof dev);
    memset(&bus, 0, sizeof bus);
    bus_hz = 0;
    dev.r[0] = 0xE5;
    reg = 0;
}

void mock_start(I2C_T *p)
{
    dev.starts++;
    p->status = 0x08;
    p->CTL0 = dev.fault == NO_SI ? 0U : I2C_CTL0_SI_Msk;
}

/* Model the controller status transitions used by the real polling driver. */
void mock_control(I2C_T *p, unsigned cmd)
{
    if (cmd == I2C_CTL_STO_SI) {
        dev.stops++;
        p->CTL0 = dev.fault == STOP_BUSY ? I2C_CTL0_STO_Msk : 0U;
        return;
    }
    if (cmd == I2C_CTL_STA_SI && p->status == 0x28) {
        dev.restarts++;
        p->status = 0x10;
        return;
    }
    switch (p->status) {
    case 0x08: /* SLA+W */
        p->status = (p->data == 0xA6 && dev.fault != NACK_W) ? 0x18 : 0x20;
        break;
    case 0x18:
        reg = p->data & 255U;
        p->status = dev.fault == NACK_REG ? 0x30 : 0x28;
        break;
    case 0x28:
        if (dev.fault == NACK_DATA) { p->status = 0x30; break; }
        dev.r[reg] = (uint8_t)p->data;
        dev.writes++;
        break;
    case 0x10: /* SLA+R */
        p->status = (p->data == 0xA7 && dev.fault != NACK_R) ? 0x40 : 0x48;
        dev.first = reg;
        dev.bytes = dev.acks = 0;
        break;
    case 0x40:
    case 0x50:
        if (dev.fault == RX_ERROR && dev.bytes == 3) { p->status = 0; break; }
        p->data = dev.r[reg];
        if (reg == 0x30) dev.r[reg] &= 0xBFU; /* reading clears SINGLE_TAP */
        if ((reg == 0x2D && dev.fault == BAD_POWER) ||
            (reg == 0x2E && dev.fault == BAD_ENABLE)) p->data = 0;
        reg = (reg + 1) & 255U;
        dev.bytes++;
        if (cmd == (I2C_CTL_SI | I2C_CTL0_AA_Msk)) {
            dev.acks++;
            p->status = 0x50;
        } else p->status = cmd == I2C_CTL_SI ? 0x58 : 0;
        break;
    default: p->status = 0;
    }
}
