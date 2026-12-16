
#include "tilt.h"

/* Histerezisli egim kontrolu */

TiltState_t Tilt_Update(TiltState_t current_state,
                        float g_x)
{
    /* Sola egim */
    if (g_x < -TILT_ENTER_G)
    {
        return TILT_LEFT;
    }

    /* Saga egim */
    if (g_x > TILT_ENTER_G)
    {
        return TILT_RIGHT;
    }

    /* Sol durumunu koru */
    if ((current_state == TILT_LEFT) &&
        (g_x < -TILT_EXIT_G))
    {
        return TILT_LEFT;
    }

    /* Sag durumunu koru */
    if ((current_state == TILT_RIGHT) &&
        (g_x > TILT_EXIT_G))
    {
        return TILT_RIGHT;
    }

    /* Denge durumu */
    return TILT_CENTER;
}
