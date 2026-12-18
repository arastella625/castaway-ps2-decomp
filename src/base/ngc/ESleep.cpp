#include "base/ngc/ESleep.h"
#include "base/ngc/EEKernel.h"

ESleep::ESleep()
{
}

ESleep::~ESleep()
{
}

void ESleep::Sleep(u32 milliseconds)
{
    DelayThread(milliseconds * 1000);
}
