#include "game/misc/WrapperPaneBase.h"
#include "game/misc/PaneItem.h"
#include "game/misc/TextItem.h"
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
    StartupInline();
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

#ifdef NON_MATCHING
// 2 of 149 words differ: the address of mItems, kept for the two AddItem calls, is computed one
// instruction later than the game's, after the loop's first value. Tried: the loop in the call,
// as a while and through a count; the list by pointer and by reference (worse).
// The dialog's title and its text, in style 5.
void DialogPaneBase::Startup()
{
    WrapperPaneBase *base = this;
    base->StartupInline();
    TextItem *title = new TextItem;
    mTitle = title;
    title->SetStyle(5);
    AddItem(mTitle);
    TextItem *text = new TextItem;
    mBody = text;
    text->SetStyle(5);
    AddItem(mBody);
}
#endif
