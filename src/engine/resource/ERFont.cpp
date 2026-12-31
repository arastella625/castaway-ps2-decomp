#include "engine/graphics/ERFont.h"
#include "base/core/EDataHeader.h"
#include "base/core/EFile.h"
#include "common/EString.h"
#include "common/StringFunctions.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/graphics/ERC.h"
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

EVec4 operator*(const EVec4 &v, const EMat4 &mat); // 0x342F68

// EMat4's copy constructor, called on a matrix that exists already.
extern "C" EMat4 *CopyMat4(EMat4 *to, const EMat4 &from) __asm__("__5EMat4RC5EMat4");

// Wii: EMat4's operator*=. It returns the matrix by value, so the caller has a spare copy.
static inline EMat4 MultiplyBy(EMat4 &mat, const EMat4 &by)
{
    EMat4 product;
    product.Mult4x4(mat, by);
    CopyMat4(&mat, product);
    return mat;
}

// The font's z on the screen. Wii: kFontZValue.
#define FONT_Z 0.0f

enum { kMaxCharacters = 22 };

#define CHARACTER(text, wide, index) ((wide) ? ((const u16 *)(text))[index] : ((const u8 *)(text))[index])

static inline EVec4 ScaledRow(const EMat4 &mat, int row, f32 s)
{
    return EVec4(s * mat.m[row][0], s * mat.m[row][1], s * mat.m[row][2], s * mat.m[row][3]);
}

// Two letters in a row, as the kerning table's key.
struct LetterPair {
    u32 mFirst;
    u32 mSecond;

    LetterPair(u32 first, u32 second) : mFirst(first), mSecond(second) {}
    operator u32() const { return mFirst << 16 | mSecond; }
};

// Moves a letter's rectangle to the middle of its matrix: the corners become half sizes, and the
// translation takes up the difference. Inlined on the Wii; name ours.
void CentreRectangle(f32 *rect, EMat4 *matrix)
{
    f32 halfWidth = (rect[2] - rect[0]) * 0.5f;
    f32 halfHeight = (rect[3] - rect[1]) * 0.5f;
    f32 x = halfWidth - rect[2];
    f32 y = halfHeight - rect[3];
    rect[0] = -halfWidth;
    rect[1] = -halfHeight;
    rect[2] = halfWidth;
    rect[3] = halfHeight;
    EVec4 offset = ScaledRow(*matrix, 0, x) + ScaledRow(*matrix, 1, y);
    (*matrix)[3].x -= offset.x;
    (*matrix)[3].y -= offset.y;
    (*matrix)[3].z -= offset.z;
    (*matrix)[3].w -= offset.w;
}

// Wii: draws the text, or only measures it when erc is 0. Letters go out in lists of 22, one page
// (texture) of the font at a time; size gets the corner where the text ends.
// Parked: 55 of 804 words differ, all from one swap: the page counter ranks above `this` for $s2 in
// the game and below it in ours. Every other word is the same, and DoDrawNormalize, the same loop
// without the AlphaTest call, matches. The counter would need one more use, or a life 8 instructions
// shorter. Tried: a dozen ways to pick the first page, seven for the last, the loop as for, while and do,
// the index written out twice, AlphaTest in five places, four forms of the counting loops.
#ifdef NON_MATCHING
void ERFont::DoDraw(void *text, bool wide, bool snapX, bool snapY, const EVec2 &where, ERC *erc, EVec2 *size,
    EWindow *, EMat4 *matrix, EVec2 *anchor, EFontMatrixType type, fontFXcommand *command)
{
    EWindow *window = EWindow::m_pCurrent3DWindow;
    EMat4 letter;
    fontFXcommand effect;
    EMat4 screen;
    if (!window && EWindow::m_pCurrentWindow) {
        screen.Ortho(0.0f, EWindow::m_pCurrentWindow->mWindowMat.m[0][0],
                     EWindow::m_pCurrentWindow->mWindowMat.m[1][1], 0.0f, 0.01f, 10.0f);
        screen[0] *= 0.5f;
        screen[1] *= -0.5f;
        EVec4 &offset = screen[3];
        offset.x = offset.x * 0.5f + 0.5f;
        offset.y = offset.y * -0.5f + 0.5f;
    } else {
        screen.Id();
    }
    const EMat4 *projection = window ? &((E3DWindow *)window)->mUnitProjection : &screen;
    if (command)
        effect = *command;
    if (!text || m_vScaler.x == 0.0f || m_vScaler.y == 0.0f) {
        if (size)
            *size = EVec2(0.0f);
        return;
    }
    LoadFont();
    EVec2 pos(where);
    EMat4 turn;
    EVec2 centre;
    if (matrix) {
        turn = *matrix;
        EVec4 &row = turn[3];
        row.x = row.y = row.z = 0.0f;
        row.w = 1.0f;
        centre = *anchor;
    }
    if (mSize->field_0xc == 1) {
        if (snapX) {
            pos.x = (f32)(int)(pos.x + 0.5f);
            if (matrix)
                centre.x = (f32)(int)(centre.x + 0.5f);
        }
        if (snapY) {
            pos.y = (f32)(int)(pos.y + 0.5f);
            if (matrix)
                centre.y = (f32)(int)(centre.y + 0.5f);
        }
    }
    f32 x = pos.x - 0.5f;
    f32 y = pos.y - 0.5f;
    pos.x = x;
    pos.y = y;
    if (matrix) {
        centre.x -= 0.5f;
        centre.y -= 0.5f;
    }
    f32 scale =
        mHeight / mData.field_0x20;
    f32 pageScale = mHeight / mSize->mSize;
    f32 ascent = mData.field_0x10 * scale + 1.0f;
    f32 top = y - (mData.field_0x14 * scale + 1.0f);
    f32 bottom = top + ((int)mSize->field_0x8 * pageScale - 1.0f);
    f32 space = mData.field_0x24 * scale * field_0x50;
    int pages = mSize->mPages.GetCount();
    EVec2 start(0.0f);
    int counts[64];
    int page;
    int last;
    if (erc) {
        erc->EnableRasterModes(0x8000, 0);
        erc->EnableRasterModes(0x40, 0);
        start = pos;
        page = field_0x70 != -1 ? field_0x70 : 0;
        last = page + pages - 1;
        if (pages > 1) {
            for (int i = 0; i < pages; i++)
                counts[i] = 0;
            int index = 0;
            for (u32 c = CHARACTER(text, wide, 0); c; c = CHARACTER(text, wide, index)) {
                EFontCharacter *character;
                if (mSize->mCharacters.Find(c, (u32 *)&character))
                    counts[character->field_0xe]++;
                index++;
            }
        } else {
            int count = 0;
            for (u32 c = CHARACTER(text, wide, 0); c; c = CHARACTER(text, wide, count))
                count++;
            counts[0] = count;
        }
    } else {
        last = 0;
        page = 0;
    }
    for (; page <= last; page++) {
        int current = page % pages;
        int letters = counts[current];
        if (erc && letters == 0)
            continue;
        f32 pixelX = 0.0f;
        f32 pixelY = 0.0f;
        f32 rects[kMaxCharacters * 16];
        f32 *out = rects;
        int count = 0;
        if (erc) {
            if (field_0x70 != current) {
                field_0x70 = current;
                ((ERShader *)mSize->mPages[current]->mShader)->Select(erc, 0);
            }
            EFontPage *sheet = mSize->mPages[current];
            pixelX =
                1.0f / (int)sheet->field_0xc;
            pixelY =
                1.0f / (int)sheet->field_0x10;
            pos = start;
            erc->AlphaTest(false, 5, 0.5f, 0);
        }
        int index = 0;
        u32 first = CHARACTER(text, wide, 0);
        u32 next;
        for (u32 c = first; c; c = next) {
            index++;
            next = CHARACTER(text, wide, index);
            EFontCharacter *character;
            if (mSize->mCharacters.Find(c, (u32 *)&character)) {
                f32 left = pos.x - 1.0f;
                f32 width = (int)(character->field_0x8 - character->field_0x4);
                width = width * field_0x50 * pageScale;
                f32 right = left + width;
                if (erc && character->field_0xe == field_0x70) {
                    f32 v0 = (int)(character->field_0xc * mSize->field_0x8) * pixelY;
                    f32 v1 = (int)((character->field_0xc + 1) * mSize->field_0x8 - 1) * pixelY;
                    f32 u0 = (int)character->field_0x4 * pixelX;
                    f32 u1 = (int)character->field_0x8 * pixelX;
                    if (matrix) {
                        letter = *matrix;
                        if (command && command->mKind) {
                            ProcessFontFX(&effect, &letter, index);
                            EVec3 middle(centre.x, centre.y, 0.0f);
                            if (!type) {
                                middle.x = (left + right) * 0.5f;
                                middle.y = (top + bottom) * 0.5f;
                                middle.z = 0.0f;
                            }
                            letter.PreTranslate(-middle);
                            letter.PostTranslate(middle);
                        }
                    }
                    *out++ = left;
                    *out++ = top;
                    *out++ = right;
                    *out++ = bottom;
                    if (matrix)
                        CentreRectangle(out - 4, &letter);
                    *out++ = u0;
                    *out++ = v1;
                    *out++ = u1;
                    *out++ = v0;
                    if (!matrix) {
                        count++;
                        if (count >= kMaxCharacters) {
                            erc->RectList(count, rects, mColor, FONT_Z);
                            count = 0;
                            out = rects;
                        }
                    } else {
                        MultiplyBy(letter, *projection);
                        *out++ = letter[0].x;
                        *out++ = letter[0].y;
                        *out++ = letter[3].x;
                        *out++ = 0.0f;
                        *out++ = letter[1].x;
                        *out++ = letter[1].y;
                        *out++ = letter[3].y;
                        *out++ = 0.0f;
                        count++;
                        if (count >= kMaxCharacters) {
                            erc->RectListRot(count, rects, mColor, FONT_Z);
                            count = 0;
                            out = rects;
                        }
                    }
                }
                pos.x = right - 1.0f;
            } else {
                pos.x += space;
            }
            if (next) {
                int kerning;
                if (!mData.field_0x28.Find(LetterPair(c, next), (u32 *)&kerning))
                    kerning = mData.field_0x18;
                f32 gap = kerning * field_0x50;
                if (mSize->field_0xc == 1) {
                    if (gap < 0.0f)
                        gap += -0.5f;
                    else
                        gap += 0.5f;
                    gap = (f32)(int)gap;
                }
                pos.x += gap * scale;
            }
        }
        if (!matrix) {
            if (erc && count > 0)
                erc->RectList(count, rects, mColor, FONT_Z);
        } else {
            if (erc && count > 0)
                erc->RectListRot(count, rects, mColor, FONT_Z);
        }
    }
    if (size) {
        f32 y = top + ascent + 0.5f;
        EVec2 end(pos.x + 0.5f, y);
        if (mSize->field_0xc == 1) {
            if (snapX)
                end.x = (f32)(int)(end.x + 0.5f);
            if (snapY)
                end.y = (f32)(int)(y + 0.5f);
        }
        size->x = end.x;
        size->y = end.y;
    }
    if (erc)
        erc->DisableRasterModes(0x8000, 0);
}
#endif

// Wii: DoDraw for positions given as parts of the window, from 0 to 1. It works in pixels and
// divides again when it stores.
void ERFont::DoDrawNormalize(void *text, bool wide, bool snapX, bool snapY, const EVec2 &where, ERC *erc,
    EVec2 *size, EWindow *window, EMat4 *matrix, EVec2 *anchor, EFontMatrixType type, fontFXcommand *command)
{
    EMat4 letter;
    fontFXcommand effect;
    if (command)
        effect = *command;
    if (!text || m_vScaler.x == 0.0f || m_vScaler.y == 0.0f) {
        if (size)
            *size = EVec2(0.0f);
        return;
    }
    LoadFont();
    EVec2 pos(where);
    EMat4 turn;
    EVec2 centre;
    if (matrix) {
        turn = *matrix;
        EVec4 &row = turn[3];
        row.x = row.y = row.z = 0.0f;
        row.w = 1.0f;
        centre = *anchor;
    }
    if (!window)
        window = EWindow::m_pCurrentWindow;
    f32 width = window ? window->mWindowMat.m[0][0] : (f32)_pGfx->mActualScreenXSize;
    f32 height = window ? window->mWindowMat.m[1][1] : (f32)_pGfx->mActualScreenYSize;
    f32 px = pos.x * width;
    pos.x = px;
    pos.y *= height;
    f32 unitX =
        1.0f / width;
    f32 unitY =
        1.0f / height;
    if (matrix) {
        centre.x *= width;
        centre.y *= height;
    }
    if (mSize->field_0xc == 1) {
        if (snapX) {
            pos.x = (f32)(int)(px + 0.5f);
            if (matrix)
                centre.x = (f32)(int)(centre.x + 0.5f);
        }
        if (snapY) {
            pos.y = (f32)(int)(pos.y + 0.5f);
            if (matrix)
                centre.y = (f32)(int)(centre.y + 0.5f);
        }
    }
    f32 x = pos.x - 0.5f;
    f32 y = pos.y - 0.5f;
    pos.x = x;
    pos.y = y;
    if (matrix) {
        centre.x -= 0.5f;
        centre.y -= 0.5f;
    }
    f32 scale =
        mHeight / mData.field_0x20;
    f32 pageScale = mHeight / mSize->mSize;
    f32 ascent = mData.field_0x10 * scale + 1.0f;
    f32 top = y - (mData.field_0x14 * scale + 1.0f);
    f32 bottom = top + ((int)mSize->field_0x8 * pageScale - 1.0f);
    f32 space = mData.field_0x24 * scale * field_0x50;
    int pages = mSize->mPages.GetCount();
    EVec2 start(0.0f);
    int counts[64];
    int page;
    int last;
    if (erc) {
        erc->EnableRasterModes(0x8000, 0);
        erc->EnableRasterModes(0x40, 0);
        start = pos;
        page = field_0x70 != -1 ? field_0x70 : 0;
        last = page + pages - 1;
        if (pages > 1) {
            for (int i = 0; i < pages; i++)
                counts[i] = 0;
            int index = 0;
            for (u32 c = CHARACTER(text, wide, 0); c; c = CHARACTER(text, wide, index)) {
                EFontCharacter *character;
                if (mSize->mCharacters.Find(c, (u32 *)&character))
                    counts[character->field_0xe]++;
                index++;
            }
        } else {
            int count = 0;
            for (u32 c = CHARACTER(text, wide, 0); c; c = CHARACTER(text, wide, count))
                count++;
            counts[0] = count;
        }
    } else {
        last = 0;
        page = 0;
    }
    for (; page <= last; page++) {
        int current = page % pages;
        int letters = counts[current];
        if (erc && letters == 0)
            continue;
        f32 pixelX = 0.0f;
        f32 pixelY = 0.0f;
        f32 rects[kMaxCharacters * 16];
        f32 *out = rects;
        int count = 0;
        if (erc) {
            if (field_0x70 != current) {
                field_0x70 = current;
                ((ERShader *)mSize->mPages[current]->mShader)->Select(erc, 0);
            }
            EFontPage *sheet = mSize->mPages[current];
            pixelX =
                1.0f / (int)sheet->field_0xc;
            pixelY =
                1.0f / (int)sheet->field_0x10;
            pos = start;
        }
        int index = 0;
        u32 first = CHARACTER(text, wide, 0);
        u32 next;
        for (u32 c = first; c; c = next) {
            index++;
            next = CHARACTER(text, wide, index);
            EFontCharacter *character;
            if (mSize->mCharacters.Find(c, (u32 *)&character)) {
                f32 left = pos.x - 1.0f;
                f32 width = (int)(character->field_0x8 - character->field_0x4);
                width = width * field_0x50 * pageScale;
                f32 right = left + width;
                if (erc && character->field_0xe == field_0x70) {
                    f32 v0 = (int)(character->field_0xc * mSize->field_0x8) * pixelY;
                    f32 v1 = (int)((character->field_0xc + 1) * mSize->field_0x8 - 1) * pixelY;
                    f32 u0 = (int)character->field_0x4 * pixelX;
                    f32 u1 = (int)character->field_0x8 * pixelX;
                    f32 drawLeft = left;
                    f32 drawTop = top;
                    f32 drawRight = right;
                    f32 drawBottom = bottom;
                    if (matrix) {
                        if (type == 1) {
                            f32 halfHeight = (drawBottom - drawTop) * 0.5f;
                            f32 halfWidth = (drawRight - drawLeft) * 0.5f;
                            EVec4 middle(drawLeft + halfWidth - centre.x, drawTop + halfHeight - centre.y,
                                         0.0f, 1.0f);
                            middle = middle * turn;
                            middle.x += centre.x;
                            middle.y += centre.y;
                            drawTop = middle.y - halfHeight;
                            drawLeft = middle.x - halfWidth;
                            drawBottom = middle.y + halfHeight;
                            drawRight = middle.x + halfWidth;
                        } else if (type == 0) {
                            f32 halfHeight = (drawBottom - drawTop) * 0.5f;
                            f32 halfWidth = (drawRight - drawLeft) * 0.5f;
                            EVec4 middle(drawLeft + halfWidth - centre.x, drawTop + halfHeight - centre.y,
                                         0.0f, 1.0f);
                            middle.x *= turn.GetScaleX();
                            middle.y *= turn.GetScaleY();
                            middle.x += centre.x;
                            middle.y += centre.y;
                            drawTop = middle.y - halfHeight;
                            drawLeft = middle.x - halfWidth;
                            drawBottom = middle.y + halfHeight;
                            drawRight = middle.x + halfWidth;
                        }
                        letter = *matrix;
                        if (command && command->mKind)
                            ProcessFontFX(&effect, &letter, index);
                    }
                    *out++ = drawLeft * unitX;
                    *out++ = drawTop * unitY;
                    *out++ = drawRight * unitX;
                    *out++ = drawBottom * unitY;
                    *out++ = u0;
                    *out++ = v1;
                    *out++ = u1;
                    *out++ = v0;
                    if (!matrix) {
                        count++;
                        if (count >= kMaxCharacters) {
                            erc->RectList(count, rects, mColor, FONT_Z);
                            count = 0;
                            out = rects;
                        }
                    } else {
                        *out++ = letter[0].x;
                        *out++ = letter[0].y;
                        *out++ = letter[3].x;
                        *out++ = 0.0f;
                        *out++ = letter[1].x;
                        *out++ = letter[1].y;
                        *out++ = letter[3].y;
                        *out++ = 0.0f;
                        count++;
                        if (count >= kMaxCharacters) {
                            erc->RectListRot(count, rects, mColor, FONT_Z);
                            count = 0;
                            out = rects;
                        }
                    }
                }
                pos.x = right - 1.0f;
            } else {
                pos.x += space;
            }
            if (next) {
                int kerning;
                if (!mData.field_0x28.Find(LetterPair(c, next), (u32 *)&kerning))
                    kerning = mData.field_0x18;
                f32 gap = kerning * field_0x50;
                if (mSize->field_0xc == 1) {
                    if (gap < 0.0f)
                        gap += -0.5f;
                    else
                        gap += 0.5f;
                    gap = (f32)(int)gap;
                }
                pos.x += gap * scale;
            }
        }
        if (!matrix) {
            if (erc && count > 0)
                erc->RectList(count, rects, mColor, FONT_Z);
        } else {
            if (erc && count > 0)
                erc->RectListRot(count, rects, mColor, FONT_Z);
        }
    }
    if (size) {
        f32 y = top + ascent + 0.5f;
        EVec2 end(pos.x + 0.5f, y);
        if (mSize->field_0xc == 1) {
            if (snapX)
                end.x = (f32)(int)(end.x + 0.5f);
            if (snapY)
                end.y = (f32)(int)(y + 0.5f);
        }
        size->x = end.x * unitX;
        size->y = end.y * unitY;
    }
    if (erc)
        erc->DisableRasterModes(0x8000, 0);
}
