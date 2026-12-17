#ifndef TEST_MOCK_H
#define TEST_MOCK_H
#include <stdint.h>
typedef enum { OK_BUS, NACK_W, NACK_REG, NACK_DATA, NACK_R, NO_SI,
               STOP_BUSY, BAD_POWER, BAD_ENABLE, RX_ERROR } Fault;
typedef struct {
    uint8_t r[256];
    Fault fault;
    unsigned starts, stops, restarts, writes, first, bytes, acks;
} MockDevice;
extern MockDevice dev;
void mock_reset(void);
#endif
