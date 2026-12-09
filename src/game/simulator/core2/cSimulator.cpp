#include "game/simulator/core/Lot.h"

// Only what the listener filter calls. The names are Wii's.
class EController {
public:
    u32 AddFilter(u32 a, const char *name, int priority); // 0x462CF0
    void RemoveFilter(u32 handle);                        // 0x462E08
};

class AptViewer {
public:
    EController *GetPlayersController() const; // 0x344EC8
};

extern AptViewer *_gpAptViewer; // 0x52570C

// The player's controller, through the Apt viewer, or null before there is one.
EController *cSimulator::GetPlayersController()
{
    if (_gpAptViewer != 0)
        return _gpAptViewer->GetPlayersController();
    return 0;
}

// While the simulator listens for input it holds a filter on the player's controller, named
// "ListenForInput", at priority 150.
void cSimulator::StartListenerFilter()
{
    if (mListenerFilter == 0) {
        EController *controller = GetPlayersController();
        if (controller != 0) {
            mListenerFilter = controller->AddFilter(0, "ListenForInput", 150);
            mListeningForInput = 1;
        }
    }
}

void cSimulator::StopListenerFilter()
{
    if (mListenerFilter != 0) {
        EController *controller = GetPlayersController();
        if (controller != 0 && mListenerFilter != 0)
            controller->RemoveFilter(mListenerFilter);
        mListenerFilter = 0;
        mListeningForInput = 0;
    }
}

int cSimulator::DoCommand(s16 command, int arg)
{
    switch (command) {
    case 0x83:
        if (field_0xc4 == arg)
            field_0xc4++;
        break;
    case 0x87:
        RemoveAllListeners();
        break;
    default:
        return 0;
    }
    return 1;
}

int cSimulator::GetFunds() const
{
    return mFunds;
}

// Funds stop at 999,999. Globals 13 and 14 hold them split at 10,000, the BHAV's view of them.
void cSimulator::SetFunds(int funds)
{
    if (funds != mFunds) {
        mFunds = funds;
        if (funds > 999999)
            mFunds = 999999;
        mGlobals[13] = mFunds % 10000;
        mGlobals[14] = mFunds / 10000;
    }
}
