#include "AptAnimation.h"
#include "AptValueGCAllocator.h"
#include "common/EGlobal.h"
#include "common/eastl.h"
#include "engine/core/EClockMan.h"
#include "engine/graphics/EGraphics.h"
#include "game/misc/CDirtyXml.h"

class IAptXmlImpl;

// Wii's names for all four.
void AptAuxPCEorGL_Initialize(int width, int height, struct AptAuxFontList *fonts); // 0x301E90
void AptInitialize(const AptInitParmsT *parms, bool debugger);                      // 0x360EB8
void AptSetXMLImplementor(IAptXmlImpl *impl);                                       // 0x363660
bool Timer_Init(EClock *clock);                                                     // 0x34F6E0
extern EClock *gpAptClock; // 0x49A710  name ours

inline AptInitParmsT::AptInitParmsT()
{
    mButtonSetSize = 0x200;
    mInputSetSize = 0x200;
    mKeyListenerCount = 0x40;
    mActionQueueSize = 0x100;
    mMaxIntervalTimers = 0x40;
    mMaxButtons = 0x100;
    mMaxNewInsts = 0x180;
    mMaxInputs = 0x40;
    mStackSize = 0x180;
    mObjectStackSize = 0x20;
    field_0x28 = 0x100;
    field_0x2c = 0x400;
    mRegisterBlockSize = 0x80;
    field_0x34 = 0x40;
    field_0x38 = 0;
    field_0x3c = 0;
}

// Wii: GetScreenXSize and GetScreenYSize are functions there. Starts Apt, the library that plays
// the menus' movies, with the game's sizes and its XML reader.
void StartItAll()
{
    AptAuxPCEorGL_Initialize(_pGfx->mActualScreenXSize, _pGfx->mActualScreenYSize, 0);
    AptInitParmsT parms;
    parms.field_0x28 = 0x8000;
    parms.mObjectStackSize = 0x80;
    parms.field_0x34 = 10;
    parms.field_0x3c = 1;
    AptInitialize(&parms, _globals.mEnableAptDebugger);
    AptSetXMLImplementor((IAptXmlImpl *)new (gpNonGCPoolManager->Allocate(sizeof(CDirtyXmlImpl))) CDirtyXmlImpl);
    Timer_Init(gpAptClock);
}
