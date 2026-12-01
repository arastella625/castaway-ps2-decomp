#include "game/misc/WrapperPaneBase.h"
#include "game/misc/PaneItem.h"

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

#ifdef NON_MATCHING
// Wii: each item is shut down and deleted, then the list's memory goes with an empty vector
// swapped in. 14 of 62 words differ: the game has an alignment nop before the label where
// the swap starts (the empty-list branch's target), ours has it later, so the words between
// are one apart. The frame is right since vector::swap has EASTL's dead copying branch.
// Tried: a for, a while, ++it with *it twice, do-while(0) around the loop, the body or the
// delete.
void WrapperPaneBase::DeleteItemList()
{
    for (PaneItem **it = mItems.begin(); it != mItems.end(); it++) {
        PaneItem *item = *it;
        item->Shutdown();
        delete item;
    }
    typedef eastl::vector<PaneItem *, eastl::allocator> ItemList;
    (ItemList(eastl::allocator("WrapperPaneBase"))).swap(mItems);
}
#endif

void DialogPaneBase::Shutdown()
{
    WrapperPaneBase::Shutdown();
}
