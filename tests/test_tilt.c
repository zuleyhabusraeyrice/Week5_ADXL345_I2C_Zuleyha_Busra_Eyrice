#include <stdio.h>
#include "tilt.h"

typedef struct {
    TiltState_t start;
    float x;
    TiltState_t expected;
} Test;

static const Test cases[] = {
    {TILT_CENTER, 0.00f, TILT_CENTER},
    {TILT_CENTER,-0.35f, TILT_CENTER},
    {TILT_CENTER, 0.35f, TILT_CENTER},
    {TILT_CENTER,-0.36f, TILT_LEFT},
    {TILT_CENTER, 0.36f, TILT_RIGHT},
    {TILT_CENTER,-0.31f, TILT_CENTER},
    {TILT_CENTER, 0.31f, TILT_CENTER},
    {TILT_LEFT,  -0.31f, TILT_LEFT},
    {TILT_RIGHT,  0.31f, TILT_RIGHT},
    {TILT_LEFT,  -0.28f, TILT_CENTER},
    {TILT_RIGHT,  0.28f, TILT_CENTER},
    {TILT_LEFT,  -0.27f, TILT_CENTER},
    {TILT_RIGHT,  0.27f, TILT_CENTER}
};

static const char *name(TiltState_t state) {
    switch (state) {
        case TILT_LEFT: return "LEFT";
        case TILT_RIGHT: return "RIGHT";
        case TILT_CENTER: return "CENTER";
        default: return "UNKNOWN";
    }
}

int main(void) {
    int passed = 0;
    int i;
    const int n = (int)(sizeof cases / sizeof cases[0]);
    for (i = 0; i < n; ++i) {
        const Test *t = &cases[i];
        TiltState_t actual = Tilt_Update(t->start, t->x);
        int ok = actual == t->expected;
        passed += ok;
        printf("%02d %s  %-6s  x=%+.2f  expected=%-6s  actual=%s\n",
               i+1, ok ? "PASS" : "FAIL", name(t->start), t->x,
               name(t->expected), name(actual));
    }
    /* 100 samples per side at the project's 50 ms sampling interval. */
    for (i = -1; i <= 1; i += 2) {
        TiltState_t expected = i < 0 ? TILT_LEFT : TILT_RIGHT;
        TiltState_t state = Tilt_Update(TILT_CENTER, i * 0.37f);
        int k;
        for (k = 0; k < 100 && state == expected; ++k)
            state = Tilt_Update(state, i * ((k % 2) ? 0.36f : 0.34f));
        int ok = k == 100 && state == expected;
        passed += ok;
        printf("%02d %s  %s stability over 100 samples\n",
               i < 0 ? n+1 : n+2, ok ? "PASS" : "FAIL", name(expected));
    }
    printf("\n%d/%d PASS\n", passed, n+2);
    return passed == n+2 ? 0 : 1;
}
