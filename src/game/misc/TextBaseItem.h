#ifndef GAME_MISC_TEXTBASEITEM_H
#define GAME_MISC_TEXTBASEITEM_H

#include "common/types.h"
#include "common/EVec4.h"
#include "game/misc/PaneItem.h"
#include "game/misc/TextBlock.h"
#include "game/ui/core/Wrapper.h"

// Wii: ItemStyle, the argument of SetStyle (Wrapper keeps one default per item kind).
typedef int ItemStyle;

// Wii: TextBaseItem, a pane item that draws one TextBlock. Fields from the Wii constructor at
// the same offsets (PaneItem is 0x20 bytes on both). PS2 vtable 0x4B4640: the destructor
// (0x19C090) stores it. GetPosX and GetPosY are new non-const virtuals at the end; the
// const ones in slots 10 and 12 stay PaneItem's.
class TextBaseItem : public PaneItem {
public:
    TextBlock mText;  // 0x20
    ItemStyle mStyle; // 0x6C  SetStyle

    TextBaseItem(ItemType type) : PaneItem(type), mStyle(0)
    {
        TextBaseItem::Startup();
        TextBaseItem::Reset();
    }
    // Inline: TextItem, MenuItem and ButtonItem's Startups repeat this body.
    virtual void Startup()
    {
        PaneItem::Startup();
        mText.SetFont(Wrapper::GetDefaultFont());
        mText.SetXPosCentered(true);
        mText.SetYPosCentered(true);
        mText.SetCenterJustify();
        mText.SetVerticalCenter(true);
        mText.SetLineGap(0.00223f);
    }
    virtual void Reset();
    virtual void CalculateSize();
    virtual void Draw(ERC *rc, f32 alpha); // 0x199688
    virtual void SetPos(EVec2 &pos);
    virtual EVec2 &GetPos();
    virtual void SetPosX(f32 value);
    virtual void SetPosY(f32 value);
    virtual void SetColor(EVec4 &color);
    virtual EVec4 &GetColor();
    virtual void SetAlpha(f32 value);
    virtual f32 GetAlpha();
    virtual void SetShadowAlpha(f32 value);
    virtual f32 GetShadowAlpha();
    virtual void SetShadowSize(f32 value);
    virtual f32 GetShadowSize();
    virtual f32 GetPosX();
    virtual f32 GetPosY();

    void SetStyle(ItemStyle style); // 0x199880
    // Wii's names, inlined on PS2 (Draw).
    ItemStyle GetStyle() const { return mStyle; }
    f32 GetFontSize() const { return mText.GetFontSize(); }
    void SetFontSize(f32 size)
    {
        mText.SetFontSize(size);
        SetDirtySize();
    }
};

#endif
