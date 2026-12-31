#include "game/AptParagraph.h"
#include "game/AptLine.h"
#include "game/AptShaderWord.h"
#include "game/simulator/utility/BString2.h"
#include "game/ui/core/UIButtonImages.h"

void AptParagraph::Draw(ERC *rc, EMat4 *matrix, const EVec4 *multiply, const EVec4 *add)
{
    if (mLines) {
        AptLine *line = mLines;
        while (line) {
            AptLine *next = line->mNext;
            line->Draw(rc, matrix, multiply, add);
            line = next;
        }
    }
}

// Build has it in place.
inline void AptParagraph::ClearInline()
{
    mCount = 0;
    if (mLines) {
        AptLine *line = mLines;
        while (line) {
            AptLine *next = line->mNext;
            delete line;
            line = next;
        }
        mLines = 0;
    }
}

void AptParagraph::Clear()
{
    ClearInline();
}

int AptParagraph::GetWideHexValue(const u16 *text, int start, int count) const
{
    u16 digits[16];
    ewcslen(text);
    int value = 0;
    ewcsncpy(digits, text + start, count);
    digits[count] = 0;
    int place = 1;
    for (int i = count - 1; i >= 0; i--) {
        if (digits[i] >= '0' && digits[i] <= '9')
            value += (digits[i] - '0') * place;
        else if (digits[i] >= 'A' && digits[i] <= 'F')
            value += (digits[i] - 'A' + 10) * place;
        else if (digits[i] >= 'a' && digits[i] <= 'f')
            value += (digits[i] - 'a' + 10) * place;
        place *= 16;
    }
    return value;
}

// Wii's name. The space, and the control characters from tab to carriage return.
static inline bool IsSpaceW(u16 c)
{
    bool space = false;
    if (c == ' ' || (c >= 9 && c <= 13))
        space = true;
    return space;
}

inline void AptParagraph::AddLine(AptLine *line)
{
    if (!mLines) {
        mLines = line;
    } else {
        AptLine *last = mLines;
        while (last->mNext)
            last = last->mNext;
        last->mNext = line;
    }
    line->mParagraph = this;
}

static inline f32 GetPixelXSize()
{
    return 0.93333334f;
}

// Wii's name, a function of AptShaderWord there.
static inline void SetShader(AptShaderWord *word, int shader)
{
    word->mShader = shader;
    word->mStringSize.y = gpFont->GetStringSize(BString2::s_empty.c_str(), 0, false).y;
    if (word->mStringSize.y < UIButtonImages::GetButtonMinSize(word->mShader))
        word->mStringSize.y = UIButtonImages::GetButtonMinSize(word->mShader);
    word->mStringSize.x = word->mStringSize.y / GetPixelXSize() + word->mSpaceWidth;
}

extern const EVec4 WT_COLOR; // 0x513910, Wii's name
static const u16 sTag[] = { '<', 0 };
static const u16 sColorTag[] = { '<', 'C', 'O', 'L', 'O', 'R', '_', 0 };
static const u16 sFontTag[] = { '<', 'F', 'O', 'N', 'T', '_', 0 };
static const u16 sButtonTag[] = { '<', 'B', 'U', 'T', 'T', 'O', 'N', '_', 0 };
static const u16 sWhiteTag[] = { '<', 'W', 'T', '>', 0 };
static const u16 sPulseTag[] = { '<', 'P', 'U', 'L', 'S', 'E', '_', 0 };
static const u16 sRockTag[] = { '<', 'R', 'O', 'C', 'K', '_', 0 };
static const u16 sRotateTag[] = { '<', 'R', 'O', 'T', 'A', 'T', 'E', '_', 0 };
static const u16 sBlinkTag[] = { '<', 'B', 'L', 'I', 'N', 'K', '_', 0 };
static const u16 sParticleTag[] = { '<', 'P', 'A', 'R', 'T', 'I', 'C', 'L', 'E', '_', 0 };
static const u16 sRumbleTag[] = { '<', 'R', 'U', 'M', 'B', 'L', 'E', '_', 0 };
static const u16 sWaveTag[] = { '<', 'W', 'A', 'V', 'E', '_', 0 };
static const u16 sOutlineTag[] = { '<', 'O', 'U', 'T', 'L', 'I', 'N', 'E', '_', 0 };
static const u16 sSearchlightTag[] = { '<', 'S', 'E', 'A', 'R', 'C', 'H', 'L', 'I', 'G', 'H', 'T', '_', 0 };
static const u16 sBulgeTag[] = { '<', 'B', 'U', 'L', 'G', 'E', '_', 0 };
static const u16 sTipsyTag[] = { '<', 'T', 'I', 'P', 'S', 'Y', '>', 0 };
static const u16 sRevealTag[] = { '<', 'R', 'E', 'V', 'E', 'A', 'L', '_', 0 };

// Wii: EVec4's own operator.
static inline EVec4 &operator*=(EVec4 &v, f32 s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
    return v;
}

// Two digits of a tag as a share of 255.
#define HEX_SHARE(start) (GetWideHexValue(word->mText, start, 2) * (1.0f / 255.0f))

// Whether the word starts with a tag.
#define HAS_TAG(tag, count) (ewcsncmp(word->mText, tag, count) == 0)

// A tag's word leaves the line once the next word has its format.
#define DROP_WORD                                                                                            \
    if (last == word)                                                                                        \
        last = next;                                                                                         \
    delete all->UnlinkWord(word);                                                                            \
    word = last;

// Lays a text out in a box: words on lines no wider than the box. A text with no tag, line feed or
// bar that fits is one word. A tag in a text formats the words after it; the ones that only drop out
// here are effects the Wii game doesn't do either.
void AptParagraph::Build(EVec2 &origin, EVec2 &bounds, f32 size, EVec4 &colour, AptStringAlignment alignment,
                         u16 *text)
{
    ClearInline();
    u16 *rest = text;
    mPrintWidth = 0.0f;
    EVec2 center((origin + bounds) * 0.5f);
    mOrigin = origin;
    mBounds = bounds;
    field_0x4 = center;
    mAlignment = alignment;
    *(EVec4 *)mBuffer = colour;
    mSize = size;
    EVec2 box;
    box.x = bounds.x - origin.x;
    box.y = bounds.y = origin.y;
    gpFont->SetSize(mSize, 1.0f, true);
    EVec2 textSize = gpFont->GetStringSize(rest, 0, false);
    field_0x2c.y = origin.y;
    bool formatted;
    if (ewcsstr(rest, sTag))
        formatted = true;
    else if (ewcschr(rest, '\n'))
        formatted = true;
    else
        formatted = ewcschr(rest, '|') != 0;
    if (!formatted && textSize.x <= box.x) {
        AptLine *line = new AptLine;
        AddLine(line);
        AptWord *word = new AptWord;
        line->AddWord(word);
        f32 x;
        if (mAlignment == 0)
            x = origin.x;
        else if (mAlignment == 1)
            x = bounds.x, x -= textSize.x;
        else
            x = box.x * 0.5f + origin.x, x -= textSize.x * 0.5f;
        EVec2 pos;
        pos.x = x + textSize.x * 0.5f;
        pos.y = origin.y + textSize.y * 0.5f;
        word->SetWord(text, ewcslen(text), pos);
        field_0x2c = word->mStringSize;
        mPrintWidth = textSize.x;
        return;
    }

    AptLine *all = new AptLine;
    all->mParagraph = this;
    u16 *stop = text + ewcslen(text);
    while (rest < stop) {
        u16 *end = rest;
        bool atEnd = false;
        bool space = false;
        bool bar = false;
        bool newline = false;
        bool open = false;
        bool close = false;
        do {
            end++;
            if (*end == '\n')
                newline = true;
            if (IsSpaceW(*end))
                space = true;
            else if (*end == '|')
                bar = true;
            else if (*end == '<')
                open = true;
            else if (*end == '>')
                close = true;
            else if (end == stop)
                atEnd = true;
        } while (!bar && !space && !atEnd && !open && !close);
        AptWord *word = new AptWord;
        all->AddWord(word);
        u32 length;
        if (space || newline || open) {
            length = end - rest;
            word->SetWord(rest, length, center);
        } else if (close) {
            length = end - rest + 1;
            word->SetWord(rest, length, center);
        } else if (bar) {
            length = end - rest + 1;
            u16 *part = new u16[length];
            ewcsncpy(part, rest, length);
            part[length - 1] = '-';
            word->SetWord(part, length, center);
            delete[] part;
        } else {
            length = ewcslen(rest);
            word->SetWord(rest, length, center);
        }
        if (newline)
            word->AddLineFeed();
        rest += length;
        while (IsSpaceW(*rest)) {
            if (*rest == '\n')
                word->AddLineFeed();
            else if (*rest == ' ')
                word->AddSpace();
            rest++;
        }
    }

    if (formatted) {
        AptWord *word = all->mWords;
        AptWord *last = word;
        while (word) {
            AptWord *next = word->mNext;
            if (ewcsstr(word->mText, sTag)) {
                if (HAS_TAG(sColorTag, 7) && ewcslen(word->mText) == 16 && next) {
                    EVec4 shade(1.0f, 0.0f, 1.0f, 1.0f);
                    shade.w = HEX_SHARE(7);
                    shade.x = HEX_SHARE(9);
                    shade.y = HEX_SHARE(11);
                    shade.z = HEX_SHARE(13);
                    next->ForceFormat(word);
                    next->mFormat->field_0x4 = true;
                    next->mAfterFormat->field_0x4 = true;
                    *next->mFormat->field_0x40 = shade;
                    *next->mAfterFormat->field_0x40 = *(EVec4 *)mBuffer;
                    DROP_WORD
                } else if (HAS_TAG(sFontTag, 5) && ewcslen(word->mText) == 9 && next) {
                    f32 scale = HEX_SHARE(6);
                    scale *= 2.56f;
                    if (scale < 0.25f)
                        scale = 0.25f;
                    next->ForceFormat(word);
                    next->mFormat->mHasSize = true;
                    next->mAfterFormat->mHasSize = true;
                    next->mFormat->mSize = mSize * scale;
                    next->mAfterFormat->mSize = mSize;
                    DROP_WORD
                } else if (HAS_TAG(sButtonTag, 8) && ewcslen(word->mText) == 11) {
                    int shader = GetWideHexValue(word->mText, 8, 2);
                    if (shader >= 0 && shader < 35) {
                        AptShaderWord *picture = new AptShaderWord;
                        SetShader(picture, shader);
                        picture->mNext = next;
                        picture->mSpaces = word->mSpaces;
                        picture->mLineFeeds = word->mLineFeeds;
                        if (word->mFormat) {
                            picture->ForceFormat(word);
                            if (picture->mFormat->mHasSize || picture->mFormat->mEndsSize)
                                picture->Resize(mSize);
                        }
                        if (all->mWords == word)
                            all->mWords = picture;
                        else
                            last->mNext = picture;
                        delete word;
                        word = picture;
                    }
                } else if (HAS_TAG(sWhiteTag, 4) && ewcslen(word->mText) == 4 && next) {
                    EVec4 shade(WT_COLOR);
                    next->ForceFormat(word);
                    next->mFormat->field_0x4 = true;
                    next->mAfterFormat->field_0x4 = true;
                    *next->mFormat->field_0x40 = shade;
                    *next->mAfterFormat->field_0x40 = *(EVec4 *)mBuffer;
                    DROP_WORD
                } else if (HAS_TAG(sPulseTag, 7) && (ewcslen(word->mText) == 18 || ewcslen(word->mText) == 14)
                           && next) {
                    DROP_WORD
                } else if (HAS_TAG(sRockTag, 6) && ewcslen(word->mText) == 13 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sRotateTag, 8) && ewcslen(word->mText) == 13 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sBlinkTag, 7) && (ewcslen(word->mText) == 16 || ewcslen(word->mText) == 12)
                           && next) {
                    EVec4 times;
                    if (ewcslen(word->mText) == 16) {
                        times.x = HEX_SHARE(7);
                        times.y = HEX_SHARE(9);
                        times.z = HEX_SHARE(11);
                        times.w = HEX_SHARE(13);
                    } else {
                        times.x = HEX_SHARE(7);
                        times.y = times.x + 0.01f;
                        times.z = HEX_SHARE(9);
                        times.w = times.z + 0.01f;
                    }
                    times *= 2.56f;
                    if (times.w == 0.0f || times.z == 0.0f || times.y == 0.0f || times.x == 0.0f
                        || times.x >= times.y || times.y >= times.z || times.z >= times.w) {
                        times.x = 0.4f;
                        times.y = 0.5f;
                        times.z = 0.6f;
                        times.w = 0.7f;
                    }
                    next->ForceFormat(word);
                    next->mFormat->field_0x8 = true;
                    *next->mFormat->mColour = times;
                    next->mFormat->mHasSize = false;
                    next->mAfterFormat->mHasSize = false;
                    DROP_WORD
                } else if (HAS_TAG(sParticleTag, 10) && ewcslen(word->mText) == 13 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sRumbleTag, 8) && ewcslen(word->mText) == 13 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sWaveTag, 6) && ewcslen(word->mText) == 11 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sOutlineTag, 9) && ewcslen(word->mText) == 16 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sSearchlightTag, 13) && ewcslen(word->mText) == 20 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sBulgeTag, 7) && ewcslen(word->mText) == 12 && next) {
                    DROP_WORD
                } else if (HAS_TAG(sTipsyTag, 7) && next) {
                    DROP_WORD
                } else if (HAS_TAG(sRevealTag, 8) && ewcslen(word->mText) == 13 && next) {
                    DROP_WORD
                }
            }
            last = word;
            word = next;
        }
    }

    f32 y = origin.y;
    do {
        AptLine *line = new AptLine;
        AddLine(line);
        f32 width = 0.0f;
        int feeds = 0;
        AptWord *word = all->mWords;
        bool big = false;
        f32 height = width;
        bool full = false;
        while (!full && word) {
            word->Resize(mSize);
            if (width == 0.0f || width + word->mStringSize.x < box.x) {
                all->mWords = all->mWords->mNext;
                if (all->mWords) {
                    if (word->mSpaces)
                        word->InsertSpace();
                    if (word->mLineFeeds)
                        full = true;
                }
                line->AddWord(word);
                word->mNext = 0;
                width += word->mStringSize.x;
                feeds = word->mLineFeeds;
                if (word->mStringSize.y > height) {
                    height = word->mStringSize.y;
                    if (word->mFormat && word->mFormat->mHasSize && word->mFormat->mSize > mSize)
                        big = true;
                    else
                        big = false;
                }
                if (width > mPrintWidth)
                    mPrintWidth = width;
            } else {
                full = true;
            }
            word = all->mWords;
        }
        if (y == origin.y && big) {
            y -= (height - textSize.y) * 0.5f;
            field_0x2c.y = y;
        }
        word = line->mWords;
        while (word) {
            AptWord *next = word->mNext;
            word->mPos.y = y + height * 0.5f;
            word = next;
        }
        f32 total = 0.0f;
        AptWord *placed;
        for (placed = line->mWords; placed; placed = placed->mNext)
            total += placed->mStringSize.x;
        if (total > field_0x2c.x)
            field_0x2c.x = total;
        f32 x;
        if (mAlignment == 0)
            x = origin.x;
        else if (mAlignment == 1)
            x = bounds.x, x -= total;
        else
            x = box.x * 0.5f + origin.x, x -= total * 0.5f;
        placed = line->mWords;
        while (placed) {
            AptWord *next = placed->mNext;
            placed->mPos.x = x + placed->mStringSize.x * 0.5f;
            x += placed->mStringSize.x;
            placed = next;
        }
        y += height;
        y += GetLineGap();
        mCount++;
        if (feeds > 0) {
            if (feeds > 20)
                feeds = 20;
            for (; feeds > 1; feeds--)
                y += textSize.y;
        }
    } while (all->mWords);
    field_0x2c.y = y - field_0x2c.y;
    field_0x2c.y -= GetLineGap();
    delete all;
}
