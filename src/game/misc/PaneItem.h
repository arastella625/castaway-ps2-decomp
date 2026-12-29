#ifndef GAME_MISC_PANEITEM_H
#define GAME_MISC_PANEITEM_H

#include "common/types.h"
#include "common/EVec2.h"

class ERC;

// Wii: ItemType, the constructor's argument (IconItem passes 3).
typedef int ItemType;

// Wii: PaneItem, the base of the items a pane lists (text, icons, buttons, nested panes).
// Fields from the Wii constructor; Wii keeps the vptr at 0 and the fields from 4, PS2 puts the
// vptr after the fields (0x1C), so PS2 = Wii - 4. PS2 vtable 0x4B49F0: the destructor
// (0x19E330) stores it, and every slot below sits where this order puts it.
class PaneItem {
public:
    ItemType mType;  // 0x00  Wii IsType
    u32 mFlags;      // 0x04  1 enabled (IsEnabled), 2 size dirty (SetDirtySize), 4 selected
    int field_0x8;   // 0x08  the constructor clears it
    EVec2 mPos;      // 0x0C
    EVec2 mSize;     // 0x14
    // vptr             0x1C

    // Wii's constructor, inlined on PS2 (DialogPaneBase::Startup).
    PaneItem(ItemType type) : mType(type), mFlags(1), field_0x8(0), mPos(0.0f, 0.0f), mSize(0.0f, 0.0f) {}
    // Inline: the subclasses' destructors repeat this body after their own.
    virtual ~PaneItem()
    {
        Startup();
        Reset();
    }
    virtual void Startup() {}
    virtual void Shutdown();
    virtual void Reset();
    virtual void CalculateSize();
    virtual void Draw(ERC *rc, f32 alpha) {}
    virtual void SetPos(EVec2 &pos);
    virtual EVec2 &GetPos();
    virtual void SetPosX(f32 value);
    virtual f32 GetPosX() const;
    virtual void SetPosY(f32 value);
    virtual f32 GetPosY() const;
    virtual void SetSize(EVec2 &size);
    virtual EVec2 &GetSize();
    virtual void SetSizeX(f32 value);
    virtual f32 GetSizeX();
    virtual void SetSizeY(f32 value);
    virtual f32 GetSizeY();

    // Wii: IsDrawBeforeApt, flag 8. The game shifts the word signed (sra, in
    // WrapperPaneBase::DrawItems), although ClearDirtySize's mask shows mFlags is unsigned.
    bool IsDrawBeforeApt() { return ((int)mFlags >> 3) & 1; }
    // Wii's names, inlined on PS2 (WrapperPaneBase::DrawBackground), with the same signed shift.
    bool IsEnabled() const { return mFlags & 1; }
    bool IsSelected() const { return ((int)mFlags >> 2) & 1; }
    bool IsWaitingToReset() { return ((int)mFlags >> 23) & 1; }
    bool IsGotAptPosX() { return ((int)mFlags >> 24) & 1; }
    bool IsGotAptPosY() { return ((int)mFlags >> 25) & 1; }
    void SetWaitingToReset(bool on)
    {
        if (on) {
            mFlags |= 0x800000;
        } else {
            mFlags &= ~0x800000;
        }
    }
    // Wii: SetDirtySize(bool), inline on PS2.
    void SetDirtySize() { mFlags |= 2; }
    void ClearDirtySize() { mFlags &= ~2; }
};

#endif
