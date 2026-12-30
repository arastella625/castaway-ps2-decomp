#include "common/EGlobal.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/cXPerson.h"

// Every tick: only the played Sim's listeners have their commands in the controller filter. A pause
// takes the filter away and the end of it brings it back; a change of Sim turns the old one's
// listeners off and the new one's on. Otherwise each is checked, and those removed meanwhile go.
void cSimulator::ListenForInputs()
{
    if (mListeners.size() == 0)
        return;
    u32 i;
    u16 lastSimID = mListenSimID;
    if (!_globals.mPlayerPerson)
        mListenSimID = 0;
    else
        mListenSimID = _globals.mPlayerPerson->GetID();
    if (IsPausedAtAll()) {
        StopListenerFilter();
        mFilterStopped = 1;
    } else if (mFilterStopped) {
        StartListenerFilter();
        for (i = 0; i < mListeners.size(); i++) {
            if (mListeners[i].mSimID == mListenSimID) {
                mListeners[i].mOn = false;
                TurnOnEvent(mListeners[i]);
            }
        }
        mFilterStopped = 0;
    }
    if (lastSimID != mListenSimID) {
        if (lastSimID) {
            for (i = 0; i < mListeners.size(); i++) {
                if (mListeners[i].mSimID == lastSimID)
                    TurnOffEvent(mListeners[i]);
            }
        }
        if (mListenSimID) {
            for (i = 0; i < mListeners.size(); i++) {
                if (mListeners[i].mSimID == mListenSimID)
                    TurnOnEvent(mListeners[i]);
            }
        }
        if (mListenCount == 0 && mListeningForInput)
            StopListenerFilter();
    } else if (mListeningForInput) {
        for (i = 0; i < mListeners.size(); i++) {
            if (mListeners[i].mOn)
                CheckForEvent(mListeners[i]);
        }
        for (i = 0; i < mListeners.size(); i++) {
            if (mListeners[i].mRemoved) {
                if (mListeners[i].mOn)
                    TurnOffEvent(mListeners[i]);
                eastl::erase_by_copy(mListeners, &mListeners[i]);
                i--;
            }
        }
        if (mListenCount == 0)
            StopListenerFilter();
    }
}
