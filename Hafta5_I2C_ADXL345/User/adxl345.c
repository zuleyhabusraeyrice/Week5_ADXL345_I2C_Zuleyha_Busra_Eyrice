#include "adxl345.h"

/* ADXL345 I2C adresi */
#define ADXL345_I2C_ADDR 0x53U

/* Ham veriden g degerine donusum katsayisi */
#define ADXL345_SCALE_G 0.0039f

#define ADXL345_I2C_FREQ 100000U
#define ADXL345_REG_DEVID 0x00U
#define ADXL345_DEVICE_ID 0xE5U
#define ADXL345_TIMEOUT 100000U

#define ADXL345_REG_POWER_CTL    0x2DU
#define ADXL345_REG_DATA_FORMAT  0x31U

#define ADXL345_MEASURE          0x08U
#define ADXL345_FULL_RES         0x08U

#define ADXL345_REG_DATAX0  0x32U
#define ADXL345_DATA_SIZE   6U

/* Surucu fonksiyonlarinin bildirimleri */

static uint8_t ADXL345_Init(ADXL345_Object_t *self);

static uint8_t ADXL345_ReadDEVID(ADXL345_Object_t *self);

static uint8_t ADXL345_ReadXYZ(ADXL345_Object_t *self,
                               ADXL345_Data_t *out_data);

/* Singleton: Tek bir sensor nesnesi */

static ADXL345_Object_t s_adxl345_instance =
{
    .i2c_port       = I2C0,
    .dev_addr       = ADXL345_I2C_ADDR,
    .scale_g        = ADXL345_SCALE_G,
    .is_initialized = 0U,

    .init           = ADXL345_Init,
    .read_devid     = ADXL345_ReadDEVID,
    .read_xyz       = ADXL345_ReadXYZ
};

/* Singleton erisim fonksiyonu */

ADXL345_Object_t *ADXL345_GetInstance(void)
{
    return &s_adxl345_instance;
}

/* I2C0 donanimini hazirla */

static void ADXL345_I2C_Init(ADXL345_Object_t *self)
{
    SYS_UnlockReg();

    /* I2C0 clock aktif */
    CLK_EnableModuleClock(I2C0_MODULE);

    /* I2C0 reset */
    SYS_ResetModule(I2C0_RST);

    /* PE13 -> I2C0 SCL */
    SYS->GPE_MFPH =
        (SYS->GPE_MFPH &
        ~SYS_GPE_MFPH_PE13MFP_Msk)
        | SYS_GPE_MFPH_PE13MFP_I2C0_SCL;

    /* PC8 -> I2C0 SDA */
    SYS->GPC_MFPH =
        (SYS->GPC_MFPH &
        ~SYS_GPC_MFPH_PC8MFP_Msk)
        | SYS_GPC_MFPH_PC8MFP_I2C0_SDA;

    SYS_LockReg();

    /* I2C haberlesmesini 100 kHz olarak baslat */
    I2C_Open(self->i2c_port, ADXL345_I2C_FREQ);
}

/* I2C isleminin tamamlanmasini kontrol et */

static uint8_t ADXL345_Wait(I2C_T *port,
                            uint32_t expected_status)
{
    uint32_t timeout = ADXL345_TIMEOUT;

    while ((port->CTL0 & I2C_CTL0_SI_Msk) == 0U)
    {
        if (--timeout == 0U)
        {
            return 0U;
        }
    }

    if (I2C_GET_STATUS(port) != expected_status)
    {
        return 0U;
    }

    return 1U;
}

/* Sensorden tek register oku */

static uint8_t ADXL345_ReadRegister(
    ADXL345_Object_t *self,
    uint8_t reg,
    uint8_t *data)
{
    I2C_T *port = self->i2c_port;

    /* START */
    I2C_START(port);

    if (!ADXL345_Wait(port, 0x08U))
        goto error;

    /* Sensor adresi + Write */
    I2C_SET_DATA(port, self->dev_addr << 1);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x18U))
        goto error;

    /* Register adresi */
    I2C_SET_DATA(port, reg);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x28U))
        goto error;

    /* Repeated START */
    I2C_SET_CONTROL_REG(port, I2C_CTL_STA_SI);

    if (!ADXL345_Wait(port, 0x10U))
        goto error;

    /* Sensor adresi + Read */
    I2C_SET_DATA(port, (self->dev_addr << 1) | 1U);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x40U))
        goto error;

    /* Tek byte oku ve NACK gonder */
    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x58U))
        goto error;

    *data = (uint8_t)I2C_GET_DATA(port);

    /* STOP */
    I2C_SET_CONTROL_REG(port, I2C_CTL_STO_SI);

    return 1U;

error:

    I2C_SET_CONTROL_REG(port, I2C_CTL_STO_SI);

    return 0U;
}

/* STOP isleminin tamamlanmasini bekle */

static uint8_t ADXL345_WaitStop(I2C_T *port)
{
    uint32_t timeout = ADXL345_TIMEOUT;

    while ((port->CTL0 & I2C_CTL0_STO_Msk) != 0U)
    {
        if (--timeout == 0U)
            return 0U;
    }

    return 1U;
}

/* Sensore register yaz */

static uint8_t ADXL345_WriteRegister(
    ADXL345_Object_t *self,
    uint8_t reg,
    uint8_t value)
{
    I2C_T *port = self->i2c_port;

    if (!ADXL345_WaitStop(port))
        return 0U;

    /* START */
    I2C_START(port);

    if (!ADXL345_Wait(port, 0x08U))
        goto error;

    /* Sensor adresi + Write */
    I2C_SET_DATA(port, self->dev_addr << 1);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x18U))
        goto error;

    /* Register adresi */
    I2C_SET_DATA(port, reg);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x28U))
        goto error;

    /* Yazilacak veri */
    I2C_SET_DATA(port, value);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x28U))
        goto error;

    /* STOP */
    I2C_SET_CONTROL_REG(port, I2C_CTL_STO_SI);

    return ADXL345_WaitStop(port);

error:

    I2C_SET_CONTROL_REG(port, I2C_CTL_STO_SI);

    return 0U;
}

/* Sensor baslatma fonksiyonu */

static uint8_t ADXL345_Init(ADXL345_Object_t *self)
{
    uint8_t value = 0U;

    self->is_initialized = 0U;

    /* I2C donanimini baslat */
    ADXL345_I2C_Init(self);

    /* Sensor kimligini dogrula */
    if (self->read_devid(self) != ADXL345_DEVICE_ID)
    {
        return 0U;
    }

    /* Full resolution, +/-2g */
    if (!ADXL345_WriteRegister(self,
                               ADXL345_REG_DATA_FORMAT,
                               ADXL345_FULL_RES))
    {
        return 0U;
    }

    /* Measurement modunu etkinlestir */
    if (!ADXL345_WriteRegister(self,
                               ADXL345_REG_POWER_CTL,
                               ADXL345_MEASURE))
    {
        return 0U;
    }

    /* Measurement bitini geri okuyarak dogrula */
    if (!ADXL345_ReadRegister(self,
                              ADXL345_REG_POWER_CTL,
                              &value))
    {
        return 0U;
    }

    if ((value & ADXL345_MEASURE) == 0U)
    {
        return 0U;
    }

    if (!ADXL345_WaitStop(self->i2c_port))
    {
        return 0U;
    }

    self->is_initialized = 1U;

    return 1U;
}

/* Sensor kimligini oku */

static uint8_t ADXL345_ReadDEVID(ADXL345_Object_t *self)
{
    uint8_t id = 0U;

    if (!ADXL345_ReadRegister(self,
                              ADXL345_REG_DEVID,
                              &id))
    {
        return 0U;
    }

    if (!ADXL345_WaitStop(self->i2c_port))
    {
        return 0U;
    }

    if (id != ADXL345_DEVICE_ID)
    {
        return 0U;
    }

    return id;
}

/* 6 byte Burst Read ile XYZ olcumu */

static uint8_t ADXL345_ReadXYZ(ADXL345_Object_t *self,
                               ADXL345_Data_t *out_data)
{
    I2C_T *port;
    uint8_t buffer[ADXL345_DATA_SIZE];
    uint8_t i;

    if ((self == 0) || (out_data == 0))
    {
        return 0U;
    }

    if (self->is_initialized == 0U)
    {
        return 0U;
    }

    port = self->i2c_port;

    if (!ADXL345_WaitStop(port))
        return 0U;

    /* START */

    I2C_START(port);

    if (!ADXL345_Wait(port, 0x08U))
        goto error;

    /* Sensor adresi + Write */

    I2C_SET_DATA(port, self->dev_addr << 1);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x18U))
        goto error;

    /* DATAX0 register adresi */

    I2C_SET_DATA(port, ADXL345_REG_DATAX0);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x28U))
        goto error;

    /* Repeated START */

    I2C_SET_CONTROL_REG(port, I2C_CTL_STA_SI);

    if (!ADXL345_Wait(port, 0x10U))
        goto error;

    /* Sensor adresi + Read */

    I2C_SET_DATA(port, (self->dev_addr << 1) | 1U);

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x40U))
        goto error;

    /* Ilk 5 byte ACK ile okunur */

    for (i = 0U; i < ADXL345_DATA_SIZE - 1U; i++)
    {
        I2C_SET_CONTROL_REG(port, (I2C_CTL_SI | I2C_CTL0_AA_Msk));

        if (!ADXL345_Wait(port, 0x50U))
            goto error;

        buffer[i] = (uint8_t)I2C_GET_DATA(port);
    }

    /* Son byte NACK ile okunur */

    I2C_SET_CONTROL_REG(port, I2C_CTL_SI);

    if (!ADXL345_Wait(port, 0x58U))
        goto error;

    buffer[5] = (uint8_t)I2C_GET_DATA(port);

    /* STOP */

    I2C_SET_CONTROL_REG(port, I2C_CTL_STO_SI);

    if (!ADXL345_WaitStop(port))
        return 0U;

    /* Low byte ve high byte birlestirme */

    out_data->raw_x =
        (int16_t)(((uint16_t)buffer[1] << 8) | buffer[0]);

    out_data->raw_y =
        (int16_t)(((uint16_t)buffer[3] << 8) | buffer[2]);

    out_data->raw_z =
        (int16_t)(((uint16_t)buffer[5] << 8) | buffer[4]);

    /* Ham verileri g birimine donustur */

    out_data->g_x = out_data->raw_x * self->scale_g;
    out_data->g_y = out_data->raw_y * self->scale_g;
    out_data->g_z = out_data->raw_z * self->scale_g;

    return 1U;

error:

    I2C_SET_CONTROL_REG(port, I2C_CTL_STO_SI);

    return 0U;
}
