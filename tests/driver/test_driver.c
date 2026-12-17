#include <stdio.h>
#include <string.h>
#include "adxl345.h"
#include "mock.h"

static unsigned total, passed;
static void check(const char *label, int ok)
{
    ++total;
    if (ok) ++passed;
    printf("%02u %s  %s\n", total, ok ? "PASS" : "FAIL", label);
}

static int init_fails(ADXL345_Object_t *s, Fault fault)
{
    mock_reset();
    dev.fault = fault;
    s->is_initialized = 1; /* a failed retry must invalidate old state */
    return !s->init(s) && !s->is_initialized && dev.stops > 0;
}

static int near_g(float x, float expected)
{
    float delta = x - expected;
    return delta > -0.00001f && delta < 0.00001f;
}

int main(void)
{
    static const uint8_t capture[] = {0x13,0,0xF2,0xFF,0xE1,0};
    static const uint8_t limits[] = {0,0x80,0xFF,0x7F,0xFF,0xFF};
    ADXL345_Object_t *s = ADXL345_GetInstance();
    ADXL345_Data_t d = {0};
    uint8_t tap = 0;
    unsigned before;
    int ok;
    check("Singleton identity", s && s == ADXL345_GetInstance());
    if (!s) return 1;
    mock_reset();
    check("Reject read before init", !s->read_xyz(s,&d) && !dev.starts);
    check("Read DEVID", s->read_devid(s) == 0xE5);
    mock_reset();
    dev.r[0] = 0x42;
    check("Reject wrong ID before any write", !s->init(s) && !s->is_initialized && !dev.writes);
    check("Address NACK on write", init_fails(s,NACK_W));
    check("Register NACK", init_fails(s,NACK_REG));
    check("Data NACK", init_fails(s,NACK_DATA));
    check("Address NACK on read", init_fails(s,NACK_R));
    check("Timeout waiting for SI", init_fails(s,NO_SI));
    check("Timeout waiting for STOP", init_fails(s,STOP_BUSY));
    check("Measurement bit missing", init_fails(s,BAD_POWER));
    check("Interrupt enable readback mismatch", init_fails(s,BAD_ENABLE));
    mock_reset();
    check("Fresh initialization after errors", s->init(s) && s->is_initialized &&
          bus_hz == 100000 && dev.r[0x31] == 8 && dev.r[0x2D] == 8);
    check("Single tap: 2 g, 20 ms, XYZ, INT1", dev.r[0x1D] == 32 && dev.r[0x21] == 32 &&
          dev.r[0x2A] == 7 && dev.r[0x2F] == 0 && dev.r[0x2E] == 64);
    before = dev.starts;
    check("Reject null output", !s->read_xyz(s,NULL) && dev.starts == before);
    mock_reset();
    memcpy(dev.r+0x32,capture,sizeof capture);
    ok = s->read_xyz(s,&d);
    check("One XYZ burst, five ACKs and final NACK", ok && dev.starts == 1 &&
          dev.restarts == 1 && dev.stops == 1 && dev.first == 0x32 &&
          dev.bytes == 6 && dev.acks == 5 && bus.status == 0x58);
    check("Logic 2 sample: signed XYZ", ok && d.raw_x == 19 && d.raw_y == -14 && d.raw_z == 225);
    check("Conversion to g", ok && near_g(d.g_x,0.0741f) && near_g(d.g_y,-0.0546f) && near_g(d.g_z,0.8775f));
    memcpy(dev.r+0x32,limits,sizeof limits);
    check("Signed limits and minus one", s->read_xyz(s,&d) && d.raw_x == -32768 &&
          d.raw_y == 32767 && d.raw_z == -1);
    mock_reset();
    dev.fault = RX_ERROR;
    d.raw_x = 11; d.raw_y = 22; d.raw_z = 33;
    check("Discard incomplete burst and send STOP", !s->read_xyz(s,&d) && dev.stops == 1 &&
          dev.bytes == 3 && d.raw_x == 11 && d.raw_y == 22 && d.raw_z == 33);
    mock_reset();
    dev.r[0x30] = 0xC0;
    check("Tap with another source set", s->read_tap(s,&tap) && tap == 1);
    check("No duplicate after source read", s->read_tap(s,&tap) && !tap);
    dev.fault = NACK_R;
    tap = 1;
    check("Failed source read cannot signal tap", !s->read_tap(s,&tap) && !tap);
    printf("\n%u/%u PASS\n",passed,total);
    return passed == total ? 0 : 1;
}
