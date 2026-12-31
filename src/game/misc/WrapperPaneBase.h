#ifndef GAME_MISC_WRAPPERPANEBASE_H
#define GAME_MISC_WRAPPERPANEBASE_H

#pragma interface

#include "common/types.h"
#include "common/eastl.h"
#include "common/EVec2.h"

class ERC;
class EResource;
class PaneItem;

// Wii: WrapperPaneBase, a pane of items inside a UI movie. No base class; fields from the
// Wii constructor and Startup, PS2 = Wii - 4 because the vptr is last (0x5C).
// PS2 vtable 0x4B4280: the destructor (0x19C4E0) stores it.
class WrapperPaneBase {
public:
    int field_0x0;                                    // 0x00  the constructor's first argument
    u32 mFlags;                                       // 0x04  1: drawn (Wii IsDrawEnabled)
    eastl::vector<PaneItem *, eastl::allocator> mItems; // 0x08
    EResource *mBackgroundShader;                     // 0x18
    EVec2 field_0x1c;                                 // 0x1C
    EVec2 field_0x24;                                 // 0x24
    f32 field_0x2c;                                   // 0x2C
    f32 mAlpha;                                       // 0x30  passed to each item's Draw
    int field_0x34;                                   // 0x34
    int field_0x38;                                   // 0x38
    int field_0x3c;                                   // 0x3C
    PaneItem *mButtons[7];                            // 0x40  Startup clears them
    // vptr                                              0x5C

    // Wii: a function; inlined on PS2. `items` is how many items there is room for.
    WrapperPaneBase(int a, int items)
        : field_0x0(a), mFlags(0), mItems(items, eastl::allocator("WrapperPaneBase")), mBackgroundShader(0),
          field_0x1c(0.0f, 0.0f), field_0x24(1.0f, 1.0f), field_0x2c(1.0f), mAlpha(1.0f), field_0x34(0),
          field_0x38(0), field_0x3c(0)
    {
        Startup();
    }
    virtual ~WrapperPaneBase();
    virtual void Startup();
    virtual void Shutdown();                          // 0x199C88
    virtual void Reset();
    virtual void DrawBackground(ERC *rc);             // 0x199E00
    virtual void DrawItems(ERC *rc, bool beforeApt);

    bool IsDrawEnabled() { return mFlags & 1; }
    // Wii: EnableDraw and SetAlpha, inlined on PS2 (TheSimsWiiNunchuckRequiredState::Reset).
    void EnableDraw()
    {
        mFlags |= 1;
        ShowEnabledButtons();
    }
    void SetBackgroundShader(u32 id); // 0x19CD40
    void ReleaseBackgroundShader();   // 0x19CD78
    void SetAlpha(f32 alpha) { mAlpha = alpha; }
    void ShowEnabledButtons(); // 0x19A1C0
    // Wii: SetItemText and the rest take an item type and an index; the SetTextItem forms
    // (type 0) are inlined on PS2 (TheSimsMaxisLogoState::Reset). The ints are the Wii's
    // ItemType and ItemStyle (both typedefs of int in game/misc).
    void SetItemText(int type, int index, const u16 *text);   // 0x19CAE8
    void SetItemFontSize(int type, int index, f32 size);      // 0x19CB78
    void SetItemStyle(int type, int index, int style);    // 0x19CBF8
    void SetItemPos(int type, int index, EVec2 &pos);         // 0x19CC50
    void SetTextItemText(int index, const u16 *text) { SetItemText(0, index, text); }
    void SetTextItemFontSize(int index, f32 size) { SetItemFontSize(0, index, size); }
    void SetTextItemStyle(int index, int style) { SetItemStyle(0, index, style); }
    void SetTextItemPos(int index, EVec2 &pos) { SetItemPos(0, index, pos); }
    void DeleteItemList();
    inline void StartupInline(); // Startup's body, for DialogPaneBase::Startup's copy
    // Wii's name; inlined on PS2.
    void AddItem(PaneItem *item)
    {
        eastl::vector<PaneItem *, eastl::allocator> &items = mItems;
        items.push_back(item);
    }
};

// Wii: DialogPaneBase, a WrapperPaneBase with a dialog's buttons. Its destructor (0x19C6C8)
// adds nothing, so it stores only WrapperPaneBase's vtable. PS2 vtable 0x4B4240.
class DialogPaneBase : public WrapperPaneBase {
public:
    class TextItem *mTitle;   // 0x60  names ours
    class TextItem *mMessage; // 0x64

    DialogPaneBase(); // not written
    virtual ~DialogPaneBase();                        // 0x19C6C8
    virtual void Startup();                           // 0x19A338
    virtual void Shutdown();
};

#endif
