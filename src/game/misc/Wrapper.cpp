#include "game/ui/core/Wrapper.h"
#include "game/misc/WrapperPaneBase.h"
#include "game/AptViewer.h"
#include "common/EGlobal.h"

typedef eastl::vector<WrapperPaneBase *, eastl::allocator> PaneList;

Wrapper::~Wrapper()
{
    WrapperShutdown();
}

void Wrapper::WrapperShutdown()
{
    for (WrapperPaneBase **i = mPanes.begin(); i != mPanes.end(); ++i) {
        WrapperPaneBase *pane = *i;
        pane->Shutdown();
        delete pane;
    }
    do {
        (PaneList(eastl::allocator("Wrapper"))).swap(mPanes);
    } while (0);
    if (mParent)
        _globals.mAptViewer->NewRemoveMessageHandler(mParent);
}

// Every pane that is not fully faded draws its background and the items behind Flash, and
// then, with field_0xa4 set, the items in front.
void Wrapper::WrapperDraw(ERC *erc)
{
    bool drawn = false;
    WrapperPaneBase **i;
    for (i = mPanes.begin(); i != mPanes.end(); ++i) {
        WrapperPaneBase *pane = *i;
        if (pane->mAlpha > 0.0f) {
            drawn = true;
            pane->DrawBackground(erc);
            pane->DrawItems(erc, true);
        }
    }
    if (drawn && field_0xa4) {
        for (i = mPanes.begin(); i != mPanes.end(); ++i) {
            WrapperPaneBase *pane = *i;
            if (pane->mAlpha > 0.0f)
                pane->DrawItems(erc, false);
        }
    }
}

void Wrapper::WrapperStartup(UIObjectBase *parent)
{
    mParent = parent;
}

WrapperPaneBase *Wrapper::AddPane(WrapperPaneBase *pane)
{
    if (!FindPane(pane))
        mPanes.push_back(pane);
    return pane;
}

WrapperPaneBase *Wrapper::FindPane(WrapperPaneBase *pane)
{
    for (WrapperPaneBase **i = mPanes.begin(); i != mPanes.end(); ++i) {
        if (*i == pane)
            return *i;
    }
    return 0;
}

void Wrapper::WrapperReset()
{
}
