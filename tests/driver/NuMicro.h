#ifndef TEST_NUMICRO_H
#define TEST_NUMICRO_H
/* Host only. Never add this directory to the Eclipse firmware include path. */
#include <stdint.h>
typedef struct { volatile unsigned CTL0; unsigned status, data; } I2C_T;
typedef struct { unsigned GPC_MFPH, GPE_MFPH; } MockSys;
extern I2C_T bus;
extern MockSys pins;
extern unsigned bus_hz;
#define I2C0 (&bus)
#define SYS (&pins)
#define SYS_UnlockReg() ((void)0)
#define SYS_LockReg() ((void)0)
#define CLK_EnableModuleClock(x) ((void)0)
#define SYS_ResetModule(x) ((void)0)
#define SYS_GPC_MFPH_PC8MFP_Msk 1U
#define SYS_GPE_MFPH_PE13MFP_Msk 1U
#define SYS_GPC_MFPH_PC8MFP_I2C0_SDA 1U
#define SYS_GPE_MFPH_PE13MFP_I2C0_SCL 1U
#define I2C_Open(p,hz) ((void)(p),bus_hz=(hz))
#define I2C_CTL0_SI_Msk 8U
#define I2C_CTL0_STO_Msk 16U
#define I2C_CTL0_AA_Msk 4U
#define I2C_CTL_SI 8U
#define I2C_CTL_STA_SI 40U
#define I2C_CTL_STO_SI 24U
#define I2C_GET_STATUS(p) ((p)->status)
#define I2C_START(p) mock_start(p)
#define I2C_SET_DATA(p,x) ((p)->data=(unsigned)(x))
#define I2C_GET_DATA(p) ((p)->data)
#define I2C_SET_CONTROL_REG(p,x) mock_control(p,x)
void mock_start(I2C_T *p);
void mock_control(I2C_T *p, unsigned command);
#endif
