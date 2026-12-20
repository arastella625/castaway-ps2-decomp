#include "game/simulator/core/Lot.h"
#include "common/EGlobal.h"

// Only what the listener filter calls. The names are Wii's.
class EController {
public:
    u32 AddFilter(u32 a, const char *name, int priority); // 0x462CF0
    void RemoveFilter(u32 handle);                        // 0x462E08
    void AddCmdToFilter(u32 handle, u32 command);         // 0x462EE8
    void RemoveCmdFromFilter(u32 handle, u32 command);    // 0x462F38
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

int cSimulator::TurnOnEvent(ListenPacket &packet)
{
    if (packet.mOn)
        return 1;
    EController *controller = GetPlayersController();
    if (controller == 0)
        return 0;
    if (!mListeningForInput)
        StartListenerFilter();
    controller->AddCmdToFilter(mListenerFilter, packet.mCommand);
    packet.mOn = true;
    mListenCount++;
    return 1;
}

int cSimulator::TurnOffEvent(ListenPacket &packet)
{
    if (!packet.mOn)
        return 1;
    EController *controller = GetPlayersController();
    if (controller == 0)
        return 0;
    controller->RemoveCmdFromFilter(mListenerFilter, packet.mCommand);
    packet.mOn = false;
    mListenCount--;
    return 1;
}

// A listener already there counts as added. A new one for the Sim being listened to is turned
// on at once.
int cSimulator::AddListener(u16 listenerID, u16 simID, ECTRL_CMD command, u16 input)
{
    for (u32 i = 0; i < mListeners.size(); i++) {
        if (mListeners[i].mListenerID == listenerID && mListeners[i].mSimID == simID &&
            mListeners[i].mCommand == command)
            return 1;
    }
    ListenPacket packet;
    packet.mListenerID = listenerID;
    packet.mSimID = simID;
    packet.mCommand = command;
    packet.mInput = input;
    packet.mOn = false;
    packet.mRemoved = false;
    if (simID == mListenSimID && !TurnOnEvent(packet))
        return 0;
    mListeners.push_back(packet);
    return 1;
}

void cSimulator::RemoveListener(u16 listenerID, u16 simID, ECTRL_CMD command, u16 input)
{
    for (u32 i = 0; i < mListeners.size(); i++) {
        if (mListeners[i].mListenerID == listenerID && mListeners[i].mSimID == simID &&
            mListeners[i].mCommand == command) {
            if (mListeners[i].mOn == true)
                TurnOffEvent(mListeners[i]);
            if (mDispatching)
                mListeners[i].mRemoved = true;
            else
                eastl::erase_by_copy(mListeners, &mListeners[i]);
            break;
        }
    }
    if (mListeners.size() == 0) {
        StopListenerFilter();
        mListenSimID = 0;
    }
}

void cSimulator::RemoveAllForListener(u16 listenerID)
{
    for (u32 i = 0; i < mListeners.size(); i++) {
        if (mListeners[i].mListenerID == listenerID) {
            if (mListeners[i].mOn == true)
                TurnOffEvent(mListeners[i]);
            if (mDispatching) {
                mListeners[i].mRemoved = true;
            } else {
                eastl::erase_by_copy(mListeners, &mListeners[i]);
                i--;
            }
        }
    }
    if (mListeners.size() == 0) {
        StopListenerFilter();
        mListenSimID = 0;
    }
}

void cSimulator::RemoveAllListeners()
{
    for (u32 i = 0; i < mListeners.size(); i++) {
        if (mListeners[i].mOn == true)
            TurnOffEvent(mListeners[i]);
    }
    mListeners.clear();
    mListenSimID = 0;
    StopListenerFilter();
}

// Wii: GetPlayerCheatsValue. The high half goes to global 0x20 through an s16, so only its
// sign survives.
int cSimulator::GetPlayerCheatsValue()
{
    int cheats = _globals.GetPlayerCheats();
    mGlobals[0x2e] = cheats;
    mGlobals[0x20] = (s16)cheats >> 16;
    return cheats;
}

void cSimulator::RestoreTrueDt()
{
    _dt = mTrueDt;
    mTrueDt = -1.0f;
}

f32 cSimulator::TranslateSpeedToFloat(SimSpeed speed)
{
    switch (speed) {
    case kSpeedNormal:
        return 1.0f;
    case kSpeedHalf:
        return 0.5f;
    case kSpeedFive:
        return 5.0f;
    case kSpeedThirty:
        return 30.0f;
    }
    return 1.0f;
}
