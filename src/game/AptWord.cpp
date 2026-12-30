#include "game/AptWord.h"

static const u16 sSpace[] = { ' ', 0 };

void AptWord::InsertSpace()
{
    int length = ewcslen(mText) + 2;
    u16 *text = (u16 *)MainHeap()->MallocWrapper(length * sizeof(u16), 0);
    ewcscpy(text, mText);
    ewcscat(text, sSpace);
    MainHeap()->Free(mText);
    mText = text;
    SetFontSize();
    mStringSize = gpFont->DoGetStringSize(mText, true, false, 0);
    if (mAfterFormat && mAfterFormat->mHasSize)
        gpFont->SetSize(mAfterFormat->mSize, 1.0f, true);
}

// Measures the word again at its own size, then puts the font back to the caller's.
void AptWord::Resize(f32 size)
{
    if (mFormat && (mFormat->mHasSize || mFormat->mEndsSize)) {
        gpFont->SetSize(mFormat->mSize, 1.0f, true);
        mStringSize = gpFont->DoGetStringSize(mText, true, false, 0);
        gpFont->SetSize(size, 1.0f, true);
    }
}
