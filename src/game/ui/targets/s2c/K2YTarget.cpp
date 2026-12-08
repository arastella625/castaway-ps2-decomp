#include "game/ui/targets/s2c/K2YTarget.h"
#include "common/EGlobal.h"
#include "game/AptViewer.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// See CasListener.h: the s2c unity has this body inline.
inline CasListener::~CasListener()
{
}

// Wii also drops its cursor reference, turns off analog-only navigation and frees its
// WiiMoteToGridInteractor; PS2 does none of those.
K2YTarget::~K2YTarget()
{
    if (mScreenLoaded) {
        _globals.mScreenManager->UnloadUIScreen((UIScreenID)0x17);
        UISimulatorSupport::play_sound(0xa9fa57fc);
        mScreenLoaded = false;
    }
    UIObjectBaseClean();
    CleanupEntry();
    CleanupRouterString();
}

void K2YTarget::CleanupEntry()
{
    if (mEntries) {
        for (int i = 0; i < mNumEntries; i++) {
            if (mEntries[i].field_0x4) {
                SimsAptFreeFunc(mEntries[i].field_0x4);
                mEntries[i].field_0x4 = 0;
                mEntries[i].field_0x4 = 0;
            }
            if (mEntries[i].field_0x0) {
                SimsAptFreeFunc(mEntries[i].field_0x0);
                mEntries[i].field_0x0 = 0;
                mEntries[i].field_0x0 = 0;
            }
        }
        delete[] mEntries;
        mEntries = 0;
    }
    mNumEntries = 0;
    m_currentEntryPtr = 0;
}

void K2YTarget::CleanupRouterString()
{
    if (mRouterString) {
        SimsAptFreeFunc(mRouterString);
        mRouterString = 0;
    }
    mRouterString = 0;
}
