// Destructors the UI's files inline and the game also has out of line. An inline function's own
// copy goes to a link-once section, which the verifier doesn't read, so they are written out here.
#define UI_DEFINES_INLINE_COPIES
#include "game/statemachine/UIObjectBase.h"
#include "game/ui/targets/tsc6/TIRTarget.h"
#include "game/ui/targets/tsc6/COLTarget.h"
#include "game/ui/targets/tsc5/SVQTarget.h"
#include "game/ui/core/CURTarget.h"
#include "game/AptWord.h"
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

AptWord::~AptWord()
{
    if (mText)
        MainHeap()->Free(mText);
    if (mFormat) {
        delete mFormat;
        if (mAfterFormat) {
            delete mAfterFormat;
            mAfterFormat = 0;
        }
    }
}

void CursorStackItem::Reset()
{
    Set(0, false, 0);
}

void CursorStackItem::Set(int id, bool visible, const char *name)
{
    mID = id;
    mVisible = visible;
    mName = name;
}

// COLTarget.cpp and SVQTarget.cpp have these inline, with the comments on them.
int COLTarget::GetNumberOfPiecesThisTab()
{
    if (mTab == 0)
        return 9;
    else
        return 9;
}

void SVQTarget::SpawnDialogsBegin()
{
    switch (mMode) {
    case 0:
    default:
        mDialogId = 0x36D8A044;
        SpawnSaveQuitDialogBox(0);
        break;
    case 1:
        mDialogId = 0x4C544D65;
        SpawnSaveQuitDialogBox(2);
        break;
    }
}

int TIRTarget::IsLoaded()
{
    return mLoaded;
}
