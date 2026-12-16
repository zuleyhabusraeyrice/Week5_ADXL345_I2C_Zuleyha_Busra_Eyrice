#include "NuMicro.h"
#include "adxl345.h"
#include "tilt.h"

/* Sensor nesneleri */
static ADXL345_Object_t * volatile sensor1;
static ADXL345_Object_t * volatile sensor2;

/* Debug degiskenleri */
static volatile uint8_t singleton_test = 0U;
static volatile uint8_t sensor_id = 0U;
static volatile uint8_t init_result = 0U;
static volatile uint8_t sensor_error = 0U;

/* Zaman sayaci */
static volatile uint32_t system_ms = 0U;

/* Sensor olcum verileri */

static ADXL345_Data_t sensor_data;

static volatile uint8_t read_result = 0U;
static volatile uint32_t read_count = 0U;

static volatile int16_t raw_x = 0;
static volatile int16_t raw_y = 0;
static volatile int16_t raw_z = 0;

static volatile float g_x = 0.0f;
static volatile float g_y = 0.0f;
static volatile float g_z = 0.0f;

/* Guncel egim durumu */

static volatile TiltState_t tilt_state = TILT_CENTER;

/* Her 1 ms'de calisir */
void SysTick_Handler(void)
{
    system_ms++;
}

/* LED pinlerini hazirla */
static void LED_Init(void)
{
    SYS->GPF_MFPH &= ~SYS_GPF_MFPH_PF8MFP_Msk;

    SYS->GPF_MFPL &= ~(SYS_GPF_MFPL_PF7MFP_Msk |
                       SYS_GPF_MFPL_PF6MFP_Msk);

    GPIO_SetMode(PF, BIT6 | BIT7 | BIT8,
                 GPIO_MODE_OUTPUT);

    PF6 = 0;
    PF7 = 0;
    PF8 = 0;
}

/* Uc LED'i birlikte kontrol et */
static void LED_SetAll(uint8_t state)
{
    PF6 = state;
    PF7 = state;
    PF8 = state;
}

/* Egim yonune gore LED kontrolu */

static void TiltLED_Update(TiltState_t state)
{
    /* Once tum LED'leri kapat */
    LED_SetAll(0U);

    switch (state)
    {
        case TILT_LEFT:

            PF8 = 1;
            break;

        case TILT_CENTER:

            PF7 = 1;
            break;

        case TILT_RIGHT:

            PF6 = 1;
            break;

        default:

            break;
    }
}

/* Sensor hata gostergesi */
static void ErrorLED_Update(uint32_t now)
{
    static uint32_t last_toggle = 0U;
    static uint8_t led_state = 0U;

    if ((now - last_toggle) >= 125U)
    {
        last_toggle = now;

        led_state ^= 1U;

        LED_SetAll(led_state);
    }
}

int32_t main(void)
{
    uint32_t last_check = 0U;

    SYS_UnlockReg();

    SystemCoreClockUpdate();

    LED_Init();

    SYS_LockReg();

    /* 1 ms SysTick */
    if (SysTick_Config(SystemCoreClock / 1000U) != 0U)
    {
        LED_SetAll(1U);

        while (1)
        {
            __WFI();
        }
    }

    /* Singleton kontrolu */
    sensor1 = ADXL345_GetInstance();
    sensor2 = ADXL345_GetInstance();

    if (sensor1 == sensor2 && sensor1 != 0)
    {
        singleton_test = 1U;
    }

    /* Sensoru baslat */
    init_result = sensor1->init(sensor1);

    if (init_result == 0U)
    {
        sensor_error = 1U;
    }
    else
    {
        sensor_id = sensor1->read_devid(sensor1);

        if (sensor_id == 0U)
        {
            sensor_error = 1U;
        }
    }

    while (1)
    {
        uint32_t now = system_ms;

        /* Sensor hatasi varsa LED alarmi */
        if (sensor_error != 0U)
        {
            ErrorLED_Update(now);
        }

        /* 50 ms aralikla tek islemde X, Y ve Z oku */
        else if ((now - last_check) >= 50U)
        {
            last_check = now;
            read_result = sensor1->read_xyz(sensor1, &sensor_data);

            if (read_result == 1U)
            {
                raw_x = sensor_data.raw_x;
                raw_y = sensor_data.raw_y;
                raw_z = sensor_data.raw_z;

                g_x = sensor_data.g_x;
                g_y = sensor_data.g_y;
                g_z = sensor_data.g_z;
                read_count++;
                /* Egim durumunu hesapla */

                tilt_state = Tilt_Update(tilt_state, g_x);

                /* LED cikislarini guncelle */

                TiltLED_Update(tilt_state);
            }
            else
            {
                sensor_error = 1U;
            }
        }

        __WFI();
    }
}
