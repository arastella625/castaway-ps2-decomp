#include "game/misc/WrapperPaneBase.h"

// The game's ~DialogPaneBase contains ~WrapperPaneBase, which also stands on its own at
// 0x19C4E0 (WrapperPaneBase.cpp). An inline one leaves no copy the verifier can check, so the
// two destructors are in two files.
inline WrapperPaneBase::~WrapperPaneBase()
{
    Shutdown();
}

DialogPaneBase::~DialogPaneBase()
{
}
