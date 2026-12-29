// Destructors the UI's files inline and the game also has out of line. An inline function's own
// copy goes to a link-once section, which the verifier doesn't read, so they are written out here.
#define UI_DEFINES_INLINE_COPIES
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/s2c/M2MTarget.h"
#include "game/ui/targets/tsc5/UICatalogItemBase.h"
#include "game/AptParagraph.h"
#include "game/AptViewer.h"

UIObjectBase::~UIObjectBase()
{
}

void *SimsAptMalloc(unsigned int size)
{
    return AptHeap()->Malloc(size, 0);
}

void SimsAptFreeFunc(void *memory)
{
    if (memory)
        AptHeap()->Free(memory);
}

M2MOwnedObject::~M2MOwnedObject()
{
}

UISimulatorSupport::UICatalogItemBase::~UICatalogItemBase()
{
}

AptParagraph::~AptParagraph()
{
    Clear();
    void *buffer = mBuffer;
    MainHeap()->Free(buffer);
}
