#include "engine/graphics/ERFont.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "common/EString.h"
#include "common/StringFunctions.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EShaderManager.h"
#include "engine/resource/EResourceCtorInline.h"
#include "engine/resource/EResourceInline.h"

extern "C" void srand(unsigned int seed);
extern "C" f32 fmodf(f32 a, f32 b);

// The library's, called for real: under its own name GCC turns fabsf into abs.s.
f32 CallFabsf(f32 x) __asm__("fabsf"); // 0x35D6E8

// SafeDelete is the key function, so the vtable is emitted here.
void ERFont::SafeDelete()
{
    delete this;
}

const ETypeInfo *ERFont::GetTypeInfo() const
{
    return &m_typeInfo;
}

const char *ERFont::GetTypeName() const
{
    return m_typeInfo.mName;
}

u32 ERFont::GetTypeKey() const
{
    return m_typeInfo.mKey;
}

u16 ERFont::GetTypeVersion() const
{
    return m_typeInfo.mVersion;
}

void *ERFont::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
}

void *ERFont::operator new(unsigned int size, void *place)
{
    return place;
}

EStorable *ERFont::New()
{
    return new ERFont;
}

void ERFont::Construct(ERFont *object)
{
    new (object) ERFont;
}

void ERFont::Destruct(ERFont *object)
{
    object->ERFont::~ERFont();
}

ERFont::ERFont() : mHeight(-1.0f), field_0x50(1.0f), mSize(0), mColor(1.0f)
{
    field_0x70 = -1;
}

ERFont::~ERFont()
{
    Deallocate();
}

#ifdef NON_MATCHING
// Neither is compared: asm_filter.py refuses the loop, which ends in a branch outside .set noreorder.
inline void ERFont::DeallocateInline()
{
    for (ENodeListNode *node = mData.mSizes.mList.Head(); node; node = node->mNext)
        ((EFontSize *)node->mData)->DeallocateShaders();
}

void ERFont::Deallocate()
{
    DeallocateInline();
}

// 'FONT' version 10. An older file has a name in place of the header.
void ERFont::Load(EFile &file)
{
    DeallocateInline();
    EDataHeader header;
    if (header.Read(file, 0x464F4E54, 10, 10)) {
        header.GetName();
        field_0x10_a = header.field_0x10;
    } else {
        EString name;
        file >> name;
    }
    file >> (EStorable &)mData;
    ENodeListNode *node = mData.mSizes.mList.Head();
    if (node) {
        mSize = (EFontSize *)node->mData;
        mHeight = mSize->mSize;
    }
}
#endif

// Asks for the shader of each page of the current size.
inline void ERFont::LoadFontInline()
{
    for (int i = 0; i < mSize->mPages.GetCount(); i++) {
        EFontPage *page = mSize->mPages[i];
        if (!page->mShader)
            page->mShader = _shaderman.AddRef(page->mShaderId, 0, 0);
    }
}

void ERFont::LoadFont()
{
    LoadFontInline();
}

void ERFont::Select(ERC *erc)
{
    LoadFontInline();
    field_0x70 = -1;
}

inline EVec2 ERFont::DoGetStringSizeInline(void *text, bool wide, bool normalize, EWindow *window)
{
    EVec2 size;
    if (normalize)
        DoDrawNormalize(text, wide, false, false, EVec2(0.0f), 0, &size, window, 0, 0, (EFontMatrixType)0, 0);
    else
        DoDraw(text, wide, false, false, EVec2(0.0f), 0, &size, window, 0, 0, (EFontMatrixType)0, 0);
    return size;
}

EVec2 ERFont::DoGetStringSize(void *text, bool wide, bool normalize, EWindow *window)
{
    return DoGetStringSizeInline(text, wide, normalize, window);
}

// UTF-8 to 16-bit characters; a byte that starts neither form is skipped. Our name.
static inline void DecodeUtf8(const char *text, u16 *to, int size)
{
    memset(to, 0, size);
    const u8 *from = (const u8 *)text;
    u8 c;
    while ((c = *from) != 0) {
        if ((s8)c >= 0) {
            *to++ = *from++;
        } else if ((c & 0xE0) == 0xC0) {
            *to++ = ((c & 0x1F) << 6) | (from[1] & 0x3F);
            from += 2;
        } else if ((c & 0xF0) == 0xE0) {
            *to++ = ((c & 0xF) << 12) | ((from[1] & 0x3F) << 6) | (from[2] & 0x3F);
            from += 3;
        } else {
            from++;
        }
    }
    *to = 0;
}

void ERFont::Draw(ERC *erc, const char *text, const EVec2 &pos, EFontAlignX alignX, EFontAlignY alignY, EVec2 *size,
                  EMat4 *matrix, EFontMatrixType type, fontFXcommand *command, bool a)
{
    if (!*text)
        return;
    u16 wide[0x1000];
    DecodeUtf8(text, wide, sizeof(wide));
    DoDrawAlign(erc, wide, true, pos, alignX, alignY, size, matrix, type, command, a);
}

f32 ERFont::GetLineSpacing(EWindow *window, bool normalize)
{
    EVec2 size;
    if (normalize)
        DoDrawNormalize((void *)"", false, false, false, EVec2(0.0f), 0, &size, window, 0, 0, (EFontMatrixType)0, 0);
    else
        DoDraw((void *)"", false, false, false, EVec2(0.0f), 0, &size, window, 0, 0, (EFontMatrixType)0, 0);
    f32 scale = 1.0f;
    if ((f32)mData.field_0x1c > 0.0f)
        scale = mData.field_0x1c;
    return size.y * scale / (mData.field_0x10 - mData.field_0x14);
}

// Rounds a position to whole pixels, in the directions asked for. Our name.
static inline void SnapPosToPixel(EVec2 &pos, bool x, bool y)
{
    if (x || y) {
        EVec2 &to = pos;
        if (x)
            to.x = (f32)(int)(pos.x + 0.5f);
        if (y)
            to.y = (f32)(int)(pos.y + 0.5f);
    }
}

void ERFont::SnapPosToPixelNormalize(EVec2 &pos, bool x, bool y, EWindow *window)
{
    if (x || y) {
        f32 width = _pGfx->mActualScreenXSize;
        f32 height = _pGfx->mActualScreenYSize;
        f32 pixelX = 1.0f / width;
        f32 pixelY = 1.0f / height;
        pos.x *= width;
        pos.y *= height;
        if (x)
            pos.x = (f32)(int)(pos.x + 0.5f);
        if (y)
            pos.y = (f32)(int)(pos.y + 0.5f);
        pos.x *= pixelX;
        pos.y *= pixelY;
    }
}

// Parked: 13 of 106 words differ, only registers: the best difference and 0.0 trade $f22 and $f23,
// and the exact match reads its entry again where the game keeps it. Tried: the entry named before
// and after the test, the two best variables swapped, the difference outside the loop, GetData as an
// inline, the test in another order, the size read first.
#ifdef NON_MATCHING
// Wii: the text's size in pixels scales with this. Picks the loaded size nearest to the height: a
// larger one that is at most twice as large before a smaller one.
void ERFont::SetSize(f32 width, f32 height, bool pick)
{
    f32 scaled = width * m_vScaler.y;
    if (m_vScaler.x != 0.0f)
        height *= m_vScaler.y / m_vScaler.x;
    if (pick) {
        EFontSize *best = 0;
        f32 bestDifference = 0.0f;
        for (ENodeListNode *node = mData.mSizes.mList.Head(); node; node = node->mNext) {
            f32 difference = ((EFontSize *)node->mData)->mSize - scaled;
            EFontSize *size = (EFontSize *)node->mData;
            if (difference == 0.0f) {
                best = (EFontSize *)node->mData;
                break;
            }
            if (!best) {
                bestDifference = difference;
                best = size;
            } else if (difference < 0.0f) {
                if (difference > bestDifference) {
                    bestDifference = difference;
                    best = size;
                }
            } else if (CallFabsf(difference) < CallFabsf(bestDifference)
                       || (bestDifference < 0.0f && size->mSize / scaled <= 2.0f)) {
                bestDifference = difference;
                best = size;
            }
        }
        mSize = best;
    }
    mHeight = scaled;
    field_0x50 = height;
}
#endif

static inline EVec2 operator*(f32 s, const EVec2 &v) { return EVec2(s * v.x, s * v.y); }

// The text twice: a black shadow at `alpha`, `scale` pixels down and to the right, then the text.
void ERFont::DrawDs(ERC *erc, const u16 *text, const EVec2 &pos, EFontAlignX alignX, EFontAlignY alignY,
                    EVec2 *size, f32 scale, f32 alpha, bool a)
{
    if (scale < 1.0f)
        scale = 1.0f;
    else
        scale = (f32)(int)scale;
    f32 pixelX = 1.0f / _pGfx->mActualScreenXSize;
    f32 pixelY = 1.0f / _pGfx->mActualScreenYSize;
    EVec2 extent = scale * EVec2(pixelX, pixelY);
    extent += pos;
    EVec4 &current = mColor;
    EVec4 color(current.x, current.y, current.z, current.w);
    EVec4 black(0.0f, 0.0f, 0.0f, alpha);
    mColor.Set(black.x, black.y, black.z, black.w);
    DoDrawAlign(erc, (void *)text, true, extent, alignX, alignY, 0, 0, (EFontMatrixType)0, 0, a);
    mColor.Set(color.x, color.y, color.z, color.w);
    DoDrawAlign(erc, (void *)text, true, pos, alignX, alignY, &extent, 0, (EFontMatrixType)0, 0, a);
    if (size)
        *size = extent;
}

// Draws the text with pos at its left, right or middle edge, and likewise up and down.
void ERFont::DoDrawAlign(ERC *erc, void *text, bool wide, EVec2 pos, EFontAlignX alignX, EFontAlignY alignY,
                         EVec2 *size, EMat4 *matrix, EFontMatrixType type, fontFXcommand *command, bool a)
{
    EVec2 extent(0.0f, 0.0f);
    if ((u32)alignX >= 1 && (u32)alignX <= 2)
        extent = DoGetStringSizeInline(text, wide, a, 0);
    else if ((u32)alignY >= 1 && (u32)alignY <= 2)
        extent = DoGetStringSizeInline((void *)"", false, a, 0);
    bool snapX;
    bool snapY;
    if (mSize->field_0xc == 1) {
        snapX = alignX == 1;
        snapY = alignY == 1;
        if (a) {
            SnapPosToPixelNormalize(pos, snapX, snapY, 0);
        } else {
            SnapPosToPixel(pos, snapX, snapY);
        }
        snapX = !snapX;
        snapY = !snapY;
    } else {
        snapY = false;
        snapX = false;
    }
    EVec2 corner;
    switch (alignX) {
    case 0:
        corner.x = pos.x;
        break;
    case 2:
        corner.x = pos.x - extent.x * 0.5f;
        break;
    case 1:
        corner.x = pos.x - extent.x;
        break;
    }
    switch (alignY) {
    case 0:
        corner.y = pos.y;
        break;
    case 2:
        corner.y = pos.y - extent.y * 0.5f;
        break;
    case 1:
        corner.y = pos.y - extent.y;
        break;
    }
    if (a)
        DoDrawNormalize(text, wide, snapX, snapY, corner, erc, size, 0, matrix, &pos, type, command);
    else
        DoDraw(text, wide, snapX, snapY, corner, erc, size, 0, matrix, &pos, type, command);
}

#define DTOR 0.0174532943f
#define RANDOM() ((f32)rand() / (f32)0x7fffffff)

// The matrix's upper three rows only, so a direction stays one. Name ours.
static inline EVec3 RotateDirection(const EVec3 &v, const EMat4 &mat)
{
    EVec3 result(v.x * mat.m[0][0] + v.y * mat.m[1][0] + v.z * mat.m[2][0],
                 v.x * mat.m[0][1] + v.y * mat.m[1][1] + v.z * mat.m[2][1],
                 v.x * mat.m[0][2] + v.y * mat.m[1][2] + v.z * mat.m[2][2]);
    return result;
}

void ERFont::ProcessFontFX(fontFXcommand *command, EMat4 *matrix, int index)
{
    EMat4 turn;
    EVec3 axis;
    f32 value;
    int distance;
    switch (command->mKind) {
    case 0:
        break;
    case 1: { // shakes; now and then a letter grows
        f32 amount = (f32)command->mAmount * 0.0000390625f;
        srand(command->mValue | ((command->mValue ^ 0xa6) << 16));
        value = RANDOM();
        matrix->m[3][0] += value * amount - amount * 0.5f;
        value = RANDOM();
        matrix->m[3][1] += value * amount - amount * 0.5f;
        value = RANDOM() * 2.0f - 1.0f;
        matrix->PreRotateZ(value * 0.0981747732f);
        value = RANDOM();
        if (value < 0.1f)
            matrix->PreScaleOutOfLine(EVec3(1.3f, 1.3f, 1.3f));
        value = RANDOM();
        command->mValue = (u8)(value * 255.0f);
        break;
    }
    case 2: // a wave along the text
        value = sinf(((f32)command->mValue + (f32)command->mLetter * ((f32)index * 0.234375f)) * 1.40625f *
                     DTOR);
        matrix->m[3][1] += value * (1.0f / 128.0f) * (f32)command->mAmount;
        break;
    case 3: // the letters around one grow
        distance = (s8)command->mLetter - index;
        index = abs(distance);
        if (index > command->mAmount)
            break;
        value = 128.0f;
        value += (f32)((command->mValue - 128) * (command->mAmount + 1 - index)) *
                 (1.0f / (f32)(command->mAmount + 1));
        value *= 1.0f / 128.0f;
        matrix->PreScaleOutOfLine(EVec3(value, value, value));
        break;
    case 4: { // tumbles
        value = (f32)command->mValue * 1.40625f;
        if (command->mValue & 1)
            value += ((f32)command->mAmount + (f32)command->mLetter * 256.0f) * 2.0f;
        else
            value -= ((f32)command->mAmount + (f32)command->mLetter * 256.0f) * 2.0f;
        value = fmodf(value, 360.0f);
        axis = EVec3(1.0f, 0.0f, 0.0f);
        turn.RotateZ(value * DTOR);
        axis = RotateDirection(axis, turn);
        turn.Rotate(axis, 45.0f * DTOR);
        EMat4 result;
        result.Mult4x4(turn, *matrix);
        *matrix = result;
        command->mValue = (command->mValue << 2) | (command->mValue >> 6);
        command->mValue ^= 0xa4;
        command->mValue = (command->mValue << 1) | (command->mValue >> 7);
        break;
    }
    case 5: // hides the letters from one on
        distance = (s8)command->mLetter - index;
        if (distance - 1 < 0) {
            matrix->PreScale(0.0f);
            matrix->m[3][1] = matrix->m[3][0] = -10.0f;
        }
        break;
    case 6:
        matrix->PreScale(1.4f);
        break;
    case 7:
    case 8:
        matrix->PreRotateZ((f32)command->mTurn * (1.0f / 32767.0f));
        break;
    }
}
