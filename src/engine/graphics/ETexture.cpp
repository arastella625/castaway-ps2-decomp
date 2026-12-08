#include "engine/graphics/ETexture.h"
#include "common/StringFunctions.h"

// Wii: the base class's test hook only prints; its arguments are unused on both builds.
void ETexture::Test1(int a, int b, int c, int d)
{
    Printf("base test\n");
}
