#include "game/misc/TextBlock.h"

void TextBlock::SetDirty()
{
    mFlags |= 0x10000000;
}

// DrawText's body with nothing to draw into: laying the text out measures it.
void TextBlock::CalcSizes()
{
    DrawText(0, 1.0f);
}
