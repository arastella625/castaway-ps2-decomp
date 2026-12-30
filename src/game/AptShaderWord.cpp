#include "game/AptShaderWord.h"

AptShaderWord::~AptShaderWord()
{
}

static const u16 sSpace[] = { ' ', 0 };

// Widens the picture by a space, measured with a word of its own.
void AptShaderWord::InsertSpace()
{
    SetFontSize();
    AptWord space;
    EVec2 pos(0.5f, 0.5f);
    space.SetWord(sSpace, 1, pos);
    mSpaceWidth = space.mStringSize.x;
    mStringSize.x += space.mStringSize.x;
    if (mAfterFormat)
        gpFont->SetSize(mAfterFormat->mSize, 1.0f, true);
}
