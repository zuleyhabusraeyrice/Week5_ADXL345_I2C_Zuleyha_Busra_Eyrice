#ifndef ADXL345_H
#define ADXL345_H

#include <stdint.h>
#include "NuMicro.h"

/* ADXL345 nesnesinin on bildirimi */
typedef struct ADXL345_Object ADXL345_Object_t;


/* Sensor olcum verileri */
typedef struct
{
    int16_t raw_x;
    int16_t raw_y;
    int16_t raw_z;

    float g_x;
    float g_y;
    float g_z;

} ADXL345_Data_t;


/* ADXL345 sensor nesnesi */
struct ADXL345_Object
{
    /* Sensorun durum bilgileri */
    I2C_T *i2c_port;
    uint8_t dev_addr;
    float scale_g;
    uint8_t is_initialized;

    /* Sensorun metotlari */
    uint8_t (*init)(ADXL345_Object_t *self);

    uint8_t (*read_devid)(ADXL345_Object_t *self);

    uint8_t (*read_xyz)(ADXL345_Object_t *self,
                        ADXL345_Data_t *out_data);

    /* Basari 1, I2C hatasi 0. Detected sadece SINGLE_TAP icin 1 olur. */
    uint8_t (*read_tap)(ADXL345_Object_t *self, uint8_t *detected);
};


/* Singleton erisim fonksiyonu */
ADXL345_Object_t *ADXL345_GetInstance(void);

#endif /* ADXL345_H */
