#include "game/AptFormat.h"
#include "game/AptWord.h"
#include "engine/core/EClockMan.h"

AptFormat::AptFormat(AptWord *word)
    : mHasSize(false), field_0x4(false), field_0x8(false), mEndsSize(false), field_0x10(0),
      field_0x14(false), field_0x18(false), field_0x1c(false), field_0x20(true), mSize(12.0f),
      field_0x28(0.0f), field_0x34(0.0f), mExtra(0), field_0x58(0.0f), mWord(word)
{
    mColour = new EVec4(0.4f, 0.5f, 0.6f, 0.7f);
    field_0x30 = new EVec4(0.4f, 0.5f, 0.6f, 0.7f);
    field_0x38 = EVec2(0.0f, 0.0f);
    field_0x40 = new EVec4;
    mStartTime = _pClockMan->GetSec(&_sysclock);
    field_0x4c = EVec3(1.0f, 0.0f, 0.0f);
    field_0x5c = EVec3(0.0f);
}

AptFormat::~AptFormat()
{
    delete field_0x40;
    delete field_0x30;
    delete mColour;
    if (mExtra) {
        delete mExtra;
        mExtra = 0;
    }
}

void AptFormat::CopyForward(AptFormat *from)
{
    mHasSize = from->mHasSize;
    field_0x4 = from->field_0x4;
    field_0x8 = from->field_0x8;
    mEndsSize = from->mEndsSize;
    field_0x10 = from->field_0x10;
    field_0x14 = from->field_0x14;
    field_0x18 = from->field_0x18;
    field_0x1c = from->field_0x1c;
    mSize = from->mSize;
    field_0x28 = from->field_0x28;
    *mColour = *from->mColour;
    *field_0x30 = *from->field_0x30;
    field_0x34 = from->field_0x34;
    field_0x38 = from->field_0x38;
    *field_0x40 = *from->field_0x40;
    if (from->mExtra) {
        if (!mExtra)
            mExtra = new AptFormatExtra;
        *mExtra = *from->mExtra;
    }
    mStartTime = from->mStartTime;
    field_0x4c = from->field_0x4c;
    field_0x58 = from->field_0x58;
    field_0x5c = from->field_0x5c;
}

extern "C" {
f32 fmodf(f32 x, f32 y);
f32 sinf(f32 x);
f32 cosf(f32 x);
}

// The clock's time, in seconds.
static inline f32 Now()
{
    return _pClockMan->GetSec(&_sysclock);
}

// Whether the four times are set and each is after the one before.
#define ARE_TIMES_SET(times)                                                                                 \
    ((times).x != 0.0f && (times).y != 0.0f && (times).z != 0.0f && (times).w != 0.0f &&                     \
     (times).x < (times).y && (times).y < (times).z && (times).z < (times).w)

// Puts the font into this word's state and steps its effect. A word calls it before it is drawn,
// and calls the format that follows it afterwards with no matrix.
void AptFormat::Draw(EMat4 *matrix, const EVec4 *multiply, const EVec4 *add)
{
    if (mHasSize)
        gpFont->SetSize(mSize, 1.0f, true);
    if (!field_0x20)
        return;
    if (field_0x4) {
        EVec4 color(*field_0x40);
        if (multiply && add)
            color.w = color.w * multiply->w + add->w;
        gpFont->SetColor(color);
    }

    // The size falls to field_0x34 between the first two times and grows back after the third.
    if (mEndsSize && ARE_TIMES_SET(*field_0x30)) {
        f32 time = fmodf(Now(), field_0x30->w);
        if (time < field_0x30->x) {
            gpFont->SetSize(mSize, 1.0f, true);
        } else if (time < field_0x30->y) {
            gpFont->SetSize(mSize - (time - field_0x30->x) / (field_0x30->y - field_0x30->x) * (mSize - field_0x34),
                            1.0f, true);
        } else if (time >= field_0x30->z) {
            gpFont->SetSize(field_0x34 + (time - field_0x30->z) / (field_0x30->w - field_0x30->z) * (mSize - field_0x34),
                            1.0f, true);
        }
    }

    // The opacity does the same between 1 and 0.18.
    EVec4 color;
    if (field_0x8 && ARE_TIMES_SET(*mColour)) {
        f32 time = fmodf(Now(), mColour->w);
        if (time >= mColour->z) {
            color = gpFont->mColor;
            color.w = (time - mColour->z) / (mColour->w - mColour->z) * 0.82f + 0.18f;
            gpFont->SetColor(color);
        } else if (time >= mColour->y) {
            color = gpFont->mColor;
            color.w = 0.18f;
            gpFont->SetColor(color);
        } else if (time >= mColour->x) {
            color = gpFont->mColor;
            color.w = 1.0f - (time - mColour->x) / (mColour->y - mColour->x) * 0.82f;
            gpFont->SetColor(color);
        }
    }

    if (field_0x10 && matrix) {
        f32 now = Now();
        if (field_0x28 == 0.0f)
            field_0x28 = now;
        f32 time;
        f32 angle;
        switch (field_0x10) {
        case 0:
            break;
        case 1:
        case 2:
            time = now - field_0x28;
            angle = sinf(time * field_0x38.x) * field_0x38.y;
            s_restoreMatrix = *matrix;
            mExtra->mBytes[0] = field_0x10 == 2 ? 7 : 8;
            *(s16 *)&mExtra->mBytes[2] = (int)(angle * 32767.0f);
            break;
        case 3:
            if (mExtra) {
                time = fmodf(now - field_0x28, field_0x38.y);
                s_restoreMatrix = *matrix;
                if (time < field_0x38.x) {
                    angle = (-cosf(time / field_0x38.x * 3.1415927f) * 0.5f + 0.5f) * 6.2831855f;
                    if (fmodf(now - field_0x28, field_0x38.y * 2.0f) >= field_0x38.y)
                        angle = 6.2831855f - angle;
                    mExtra->mBytes[0] = 7;
                    *(s16 *)&mExtra->mBytes[2] = (int)(angle * 32767.0f);
                } else {
                    mExtra->mBytes[0] = 0;
                    *(s16 *)&mExtra->mBytes[2] = 0;
                }
            }
            break;
        case 4:
            *matrix = s_restoreMatrix;
            break;
        }
    }

    int length = 1;
    if (mWord->mText)
        length = ewcslen(mWord->mText);
    if (!mExtra)
        return;
    f32 now;
    switch (mExtra->mBytes[0]) {
    case 1:
        now = Now();
        if (now - mStartTime > 1.0f / mExtra->mBytes[3]) {
            mStartTime = now;
            mExtra->mBytes[1] = (int)(fmodf(now, 1.0f) * 256.0f);
        }
        break;
    case 2:
        mExtra->mBytes[1] = (int)fmodf((Now() - mStartTime) * 560.0f, 256.0f);
        break;
    case 3: {
        int letter = (int)((Now() - mStartTime) * 15.0f) % (length * 2);
        if (letter > length - 1)
            letter = length * 2 - 1 - letter;
        mExtra->mBytes[3] = letter < 128 ? letter : 127;
        break;
    }
    case 4:
        now = (Now() - mStartTime) * 60.0f;
        mExtra->mBytes[2] = (int)now;
        mExtra->mBytes[3] = (int)now >> 8;
        break;
    case 5: {
        now = Now();
        int letter = (int)((now - mStartTime) * (mExtra->mBytes[1] * 0.0390625f));
        if (letter >= length + mExtra->mBytes[2]) {
            mStartTime = now;
            letter = 0;
        }
        mExtra->mBytes[3] = letter < 128 ? letter : 127;
        break;
    }
    case 6:
    case 7:
    case 8:
        break;
    }
}
