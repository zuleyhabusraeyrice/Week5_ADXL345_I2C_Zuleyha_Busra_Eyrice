#include "NuMicro.h"

int32_t main(void)
{
    SYS_UnlockReg();

    SystemCoreClockUpdate();

    SYS_LockReg();

    while (1)
    {

    }
}
