#include "game/ui/targets/tsc6/MODTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"

void MODTarget::SetVariable(const char *a, const char *b)
{
}

void MODTarget::Update()
{
}

void MODTarget::ShowMood()
{
    _globals.mAptViewer->NewCallFunction("hudShow", 0, 0, 0);
    mMoodShown = 1;
}

void MODTarget::HideMood()
{
    _globals.mAptViewer->NewCallFunction("hudHide", 0, 0, 0);
    mMoodShown = 0;
}

// The mood panel's eight bars in catalog rating order; anything else is rating 14.
int MODTarget::MapBarToCatalogRating(int bar)
{
    switch (bar) {
    case 0:
        return 0x11;
    case 1:
        return 3;
    case 2:
        return 2;
    case 3:
        return 0;
    case 4:
        return 5;
    case 5:
        return 4;
    case 6:
        return 1;
    case 7:
        return 6;
    }
    return 0xe;
}
