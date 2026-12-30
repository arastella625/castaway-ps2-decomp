#include "common/EGlobal.h"
#include "engine/graphics/ERC.h"
#include "engine/graphics/ERFont.h"
#include "engine/graphics/ERShader.h"
#include "game/statemachine/UIObjectBase.h"

enum { kLineLength = 0x50 };
// The line being filled. Name ours.
extern u16 g_controllerMessageLine[kLineLength]; // 0x529408

static inline bool IsSpace(u16 c) { return c == ' ' || (c >= '\t' && c <= '\r'); }

// Draws text over a filled screen, broken into centred lines that fit between the safe edges. A
// line ends at a newline, before the word that goes over the edge, or at 0x4e characters.
void DrawControllerMessage(ERC *erc, const u16 *text)
{
    _globals.mDefaultShader->Select(erc, 0);
    erc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(0.4921875f, 0.5859375f, 0.9609375f, 0.99f), 0.0f);
    ERFont *font = _globals.mFont;
    EVec2 margin(0.01f);
    font->SetSize(18.0f, 1.0f, true);
    font->Select(erc);
    EVec2 pos(0.5f, 0.25f);
    f32 left = pos.x;
    f32 spacing = font->GetLineSpacing(0, true);
    EVec2 topLeft(UIObjectBase::SAFE_LEFT, UIObjectBase::SAFE_TOP);
    EVec2 bottomRight(UIObjectBase::SAFE_RIGHT, UIObjectBase::SAFE_BOTTOM);
    f32 width = bottomRight.x - topLeft.x - margin.x * 12.0f;
    const u16 *next = text;
    while (*next) {
        memset(g_controllerMessageLine, 0, sizeof(g_controllerMessageLine));
        int length = 0;
        u16 *out = g_controllerMessageLine;
        bool done = false;
        int lastSpace = 0;
        while (*next && !done) {
            *out = *next;
            if (*next == '\n') {
                next++;
                done = true;
                continue;
            }
            if (IsSpace(*next))
                lastSpace = length;
            EVec2 size = font->DoGetStringSize(g_controllerMessageLine, true, true, 0);
            bool tooWide = size.x > width;
            if (tooWide) {
                int back = length - lastSpace;
                done = true;
                if (back) {
                    if (length == back) {
                        back = 0;
                        next--;
                    }
                    length -= back;
                    next -= back;
                    g_controllerMessageLine[length] = 0;
                } else {
                    g_controllerMessageLine[length] = 0;
                }
                length--;
            }
            length++;
            out++;
            next++;
            if (length >= kLineLength - 2)
                break;
        }
        if (done || g_controllerMessageLine[0]) {
            g_controllerMessageLine[length] = 0;
            font->SetColor(_WHITE);
            font->DrawDs(erc, g_controllerMessageLine, pos, (EFontAlignX)2, (EFontAlignY)0, &pos, 2.0f, 1.0f, true);
            pos.x = left;
            pos.y += spacing;
        }
    }
}
