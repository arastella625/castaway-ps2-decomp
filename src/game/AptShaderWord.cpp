#include "game/AptShaderWord.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERShader.h"
#include "game/simulator/utility/BString2.h"
#include "game/ui/core/UIButtonImages.h"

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

// Wii's name: how wide a pixel is next to its height.
static inline f32 GetPixelXSize()
{
    return 0.93333334f;
}

// Measures the picture again at the word's own size, then puts the font back to the caller's.
void AptShaderWord::Resize(f32 size)
{
    if (mFormat && (mFormat->mHasSize || mFormat->mEndsSize)) {
        gpFont->SetSize(mFormat->mSize, 1.0f, true);
        EVec2 text = gpFont->GetStringSize(BString2::s_empty.c_str(), 0, false);
        mStringSize.y = text.y;
        if (mStringSize.y < UIButtonImages::GetButtonMinSize(mShader))
            mStringSize.y = UIButtonImages::GetButtonMinSize(mShader);
        mStringSize.x = mStringSize.y / GetPixelXSize() + mSpaceWidth;
        gpFont->SetSize(size, 1.0f, true);
    }
}

// The picture, as tall as a line of text, about its middle.
void AptShaderWord::Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add)
{
    EVec4 color(1.0f);
    f32 rects[16];
    ERShader *shader = (ERShader *)UIButtonImages::GetButtonShader(mShader);
    if (!shader)
        return;
    if (mFormat)
        mFormat->Draw(matrix, multiply, add);
    if (multiply && add)
        color.w = color.w * multiply->w + add->w;
    mStringSize.y = gpFont->GetStringSize(BString2::s_empty.c_str(), 0, false).y;
    if (mStringSize.y < UIButtonImages::GetButtonMinSize(mShader))
        mStringSize.y = UIButtonImages::GetButtonMinSize(mShader);
    mStringSize.x = mStringSize.y / GetPixelXSize();
    EVec2 pos(mPos);
    shader->Select(rc, 0);

    rects[0] = mStringSize.x * -0.5f;
    rects[1] = mStringSize.y * -0.5f;
    rects[2] = -rects[0];
    rects[3] = -rects[1];
    EVec4 moved = (*matrix)[0] * (pos.x - mSpaceWidth * 0.5f) + (*matrix)[1] * pos.y;
    pos = *(EVec2 *)&moved;
    rects[4] = 0.0f;
    rects[5] = 1.0f;
    rects[6] = 1.0f;
    rects[7] = 0.0f;
    E3DWindow *window = (E3DWindow *)EWindow::m_pCurrent3DWindow;
    EMat4 identity;
    const EMat4 &projection = window ? window->mUnitProjection : identity;
    rects[8] = (*matrix)[0].x * projection[0].x;
    rects[9] = (*matrix)[0].y * projection[1].y;
    rects[10] = ((*matrix)[3].x + pos.x) * projection[0].x + projection[3].x;
    rects[11] = 0.0f;
    rects[12] = (*matrix)[1].x * projection[0].x;
    rects[13] = (*matrix)[1].y * projection[1].y;
    rects[14] = ((*matrix)[3].y + pos.y) * projection[1].y + projection[3].y;
    rects[15] = 0.0f;
    rc->RectListRot(1, rects, color, 0.0f);
    gpFont->Select(rc);
    if (mFormat && mAfterFormat)
        mAfterFormat->Draw(0, multiply, add);
}
