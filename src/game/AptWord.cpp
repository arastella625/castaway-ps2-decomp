#include "game/AptWord.h"
#include "common/FastSqrt.h"
#include "engine/graphics/ERC.h"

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

extern "C" {
f32 sinf(f32 x);
f32 cosf(f32 x);
}

// Wii: EVec4's assignment from an EVec3, which leaves w as it is.
static inline void SetXYZ(EVec4 &to, const EVec3 &from)
{
    to.x = from.x;
    to.y = from.y;
    to.z = from.z;
}

// Wii's name. The game leaves the z terms out, its caller's z being 0.
static inline EVec3 VectorRotate(const EMat4 &matrix, const EVec3 &v)
{
    EVec3 turned;
    turned.x = v.x * matrix.m[0][0] + v.y * matrix.m[1][0];
    turned.y = v.x * matrix.m[0][1] + v.y * matrix.m[1][1];
    turned.z = v.x * matrix.m[0][2] + v.y * matrix.m[1][2];
    return turned;
}

// The sum of a place and a step whose y is 0, which the game leaves out.
static inline EVec2 AddAcross(const EVec2 &pos, const EVec2 &step)
{
    return EVec2(pos.x + step.x, pos.y);
}

// The word, with its middle at `at`.
#define DRAW_TEXT(at, command)                                                                              \
    gpFont->Draw(rc, mText, at, (EFontAlignX)2, (EFontAlignY)2, 0, matrix, (EFontMatrixType)type,           \
                 (fontFXcommand *)(command), false)

// The word in its format's state: the outline and the circling copy first where it has them, a
// black copy behind light text otherwise, then the text itself.
void AptWord::Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add)
{
    int type = 1;
    EVec2 pos(mPos);
    AptFormatExtra *extra = 0;
    if (mFormat) {
        if (mAfterFormat && (mFormat->field_0x4 || mFormat->field_0x8)) {
            *mAfterFormat->field_0x40 = gpFont->mColor;
            mAfterFormat->field_0x4 = true;
        }
        mFormat->Draw(matrix, multiply, add);
        extra = mFormat->mExtra;
        if ((u32)(mFormat->field_0x10 - 2) <= 1)
            type = 0;
    }
    EVec4 color(gpFont->mColor);
    EVec2 offset(2.0f, 2.0f);
    EVec4 shade;
    if (mFormat && mFormat->field_0x18) {
        SetXYZ(shade, mFormat->field_0x4c);
        shade.w = color.w;
        gpFont->SetColor(shade);
        AptFormatExtra command;
        command.mBytes[0] = 6;
        DRAW_TEXT(pos, &command);
        DRAW_TEXT(AddAcross(pos, EVec2(offset.x * 1.25f, 0.0f)), &command);
        gpFont->SetColor(color);
    }
    if (mFormat && mFormat->field_0x1c) {
        EVec2 around(cosf(mFormat->field_0x58), sinf(mFormat->field_0x58));
        around *= 2.0f;
        around.y *= 0.5f;
        EMat4 turn;
        turn.RotateZ(0.78539824f);
        EVec3 turned = VectorRotate(turn, EVec3(around.x, around.y, 0.0f));
        around = *(EVec2 *)&turned;
        mFormat->field_0x58 += _dt * 4.0f / fastsqrtf(around.x * around.x + around.y * around.y);
        offset.x *= around.x;
        offset.y *= around.y;
        if (matrix) {
            matrix->m[3][0] += offset.x;
            matrix->m[3][1] += offset.y;
        } else {
            pos += offset;
        }
        SetXYZ(shade, mFormat->field_0x5c);
        shade.w = color.w;
        gpFont->SetColor(shade);
        DRAW_TEXT(pos, extra);
        gpFont->SetColor(color);
        if (matrix) {
            matrix->m[3][0] -= offset.x;
            matrix->m[3][1] -= offset.y;
        }
    } else if (color.x > 0.5f && color.y > 0.5f && color.z > 0.5f) {
        shade = _BLACK;
        shade.w = color.w;
        gpFont->SetColor(shade);
        // BUG: no check for a null matrix here, unlike above.
        f32 x = matrix->m[3][0];
        f32 y = matrix->m[3][1];
        matrix->m[3][0] = x + offset.x;
        matrix->m[3][1] = y + offset.y;
        DRAW_TEXT(pos, extra);
        matrix->m[3][0] = x;
        matrix->m[3][1] = y;
        gpFont->SetColor(color);
    }
    DRAW_TEXT(pos, extra);
    if (mFormat && mAfterFormat)
        mAfterFormat->Draw(matrix, multiply, add);
}
