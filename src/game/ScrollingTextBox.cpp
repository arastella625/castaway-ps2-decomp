#include "game/ScrollingTextBox.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec4.h"
#include "engine/manager/EShaderManager.h"

ScrollingTextBox::~ScrollingTextBox()
{
    EVec4 *lines = mLines;
    if (lines)
        MainHeap()->Free(lines);
    delete[] mText;
    _shaderman.DelRefAsync(0x849F54BD, 1);
    mShader = 0;
}
