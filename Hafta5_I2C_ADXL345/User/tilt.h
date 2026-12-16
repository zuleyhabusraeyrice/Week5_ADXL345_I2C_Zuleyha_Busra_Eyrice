#ifndef TILT_H
#define TILT_H

/* Egim esikleri */

#define TILT_ENTER_G  0.35f
#define TILT_EXIT_G   0.28f

/* Egim durumlari */

typedef enum
{
    TILT_CENTER = 0,
    TILT_LEFT,
    TILT_RIGHT

} TiltState_t;


/* Egim karar fonksiyonu */

TiltState_t Tilt_Update(TiltState_t current_state,
                        float g_x);

#endif
