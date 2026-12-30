#include "engine/utility/Log2.h"

// Wii: counts how many halvings reach 0.
int log2down(int value)
{
    int log = -1;
    do {
        value >>= 1;
        log++;
    } while (value);
    return log;
}
