#include "game/misc/WrapperPaneBase.h"
#include "game/misc/PaneItem.h"
#include "game/misc/TextBaseItem.h"
#include "engine/manager/EShaderManager.h"
#include "game/level/EResource.h"

WrapperPaneBase::~WrapperPaneBase()
{
    Shutdown();
}

void WrapperPaneBase::Reset()
{
}

void WrapperPaneBase::Startup()
{
    mItems.clear();
    for (int i = 6; i >= 0; i--) {
        mButtons[i] = 0;
    }
}

// Wii: items flagged to draw before the movie draw in the first pass, the rest after it.
void WrapperPaneBase::DrawItems(ERC *rc, bool beforeApt)
{
    if (IsDrawEnabled() && mAlpha != 0.0f) {
        for (PaneItem **it = mItems.begin(); it != mItems.end(); it++) {
            PaneItem *item = *it;
            if (beforeApt == item->IsDrawBeforeApt()) {
                item->Draw(rc, mAlpha);
            }
        }
    }
}

// Wii: each item is shut down and deleted, then the list's memory goes with an empty vector
// swapped in, inside a do-while (0): that is a macro in the original, and it aligns the label
// before it.
void WrapperPaneBase::DeleteItemList()
{
    for (PaneItem **it = mItems.begin(); it != mItems.end(); it++) {
        PaneItem *item = *it;
        item->Shutdown();
        delete item;
    }
    typedef eastl::vector<PaneItem *, eastl::allocator> ItemList;
    do {
        (ItemList(eastl::allocator("WrapperPaneBase"))).swap(mItems);
    } while (0);
}

void DialogPaneBase::Shutdown()
{
    WrapperPaneBase::Shutdown();
}

// Wii keeps the manager's AddRef(id, 0, 0) behind a macro; _shaderman is the shader one.
void WrapperPaneBase::SetBackgroundShader(u32 id)
{
    mBackgroundShader = _shaderman.AddRef(id, 0, 0);
}

void WrapperPaneBase::ReleaseBackgroundShader()
{
    RESOURCE_DELREF(mBackgroundShader);
}

// The index-th item of a type, or 0. Name ours.
static inline PaneItem *FindItem(eastl::vector<PaneItem *, eastl::allocator> &items, int type, int index)
{
    int count = 0;
    for (PaneItem **it = items.begin(); it != items.end(); it++) {
        PaneItem *item = *it;
        if (item->mType == type) {
            if (count == index)
                return item;
            count++;
        }
    }
    return 0;
}

void WrapperPaneBase::SetItemText(int type, int index, const u16 *text)
{
    TextBaseItem *item = (TextBaseItem *)FindItem(mItems, type, index);
    if (text) {
        item->mText.field_0x0 = (int)text;
        item->mText.SetDirty();
        item->SetDirtySize();
    }
}

void WrapperPaneBase::SetItemFontSize(int type, int index, f32 size)
{
    TextBaseItem *item = (TextBaseItem *)FindItem(mItems, type, index);
    item->SetFontSize(size);
}

void WrapperPaneBase::SetItemStyle(int type, int index, int style)
{
    TextBaseItem *item = (TextBaseItem *)FindItem(mItems, type, index);
    item->SetStyle(style);
}

void WrapperPaneBase::SetItemPos(int type, int index, EVec2 &pos)
{
    PaneItem *item = FindItem(mItems, type, index);
    item->SetPos(pos);
}
