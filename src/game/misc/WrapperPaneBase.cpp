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
// swapped in. The size is the game's (62 words) but the frame is 0x10 smaller (0x70 against
// 0x80), which moves every stack offset; the swap is otherwise right. Tried: swapping the
// pointers by hand, eastl::swap on each, a named allocator local, a temporary vector built
// from a temporary allocator.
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
