#include "game/PlayerCheats.h"
#include "common/EGlobal.h"
#include "engine/utility/EController.h"

int PlayerCheats::GetNextIndex(int &index) const
{
    index++;
    if (index >= kNumButtons)
        index = 0;
    return index;
}

bool PlayerCheats::IsSingleButton(u16 buttons) const
{
    bool single = false;
    for (int i = 0; i < 16; i++) {
        if ((buttons >> i) & 1) {
            if (!single) {
                single = true;
            } else {
                single = false;
                break;
            }
        }
    }
    return single;
}

void PlayerCheats::PurgeBtnMemory()
{
    mPurge = 0;
    mIndex = 0;
    for (int i = kNumButtons - 1; i >= 0; i--)
        mButtons[i] = 0;
}

u16 PlayerCheats::CreateBtnMask() const
{
    u16 mask = 0;
    for (int i = 0; i < kNumButtons; i++)
        mask |= mButtons[i];
    return mask;
}

// A cheat's sequence is looked for from each place in the ring, once all of its buttons have
// been pressed. A second without a button, or a button no cheat uses, starts over.
bool PlayerCheats::Capture(EController *controller)
{
    bool toggled = false;
    u16 button = controller->GetBtnPressedMask(0xFFFFFFFF);
    if (!IsSingleButton(button) || !(button & _globals.GetAllPlayerCheatsMask())) {
        mPurge = 1;
        return false;
    }
    f32 time = _pClockMan->GetSec(&mClock) * 1000.0f;
    bool late = time >= mLastTime + 1000.0f;
    mLastTime = time;
    if (late)
        mPurge = 1;
    if (mPurge)
        PurgeBtnMemory();
    mButtons[mIndex] = button;
    u16 mask = CreateBtnMask();
    for (int cheat = 0; cheat < EGlobal::kNumPlayerCheats; cheat++) {
        if ((mask & _globals.GetPlayerCheatsMask(cheat)) == _globals.GetPlayerCheatsMask(cheat)) {
            int start = mIndex;
            while (GetNextIndex(start) != mIndex) {
                if (mButtons[start] && _globals.GetPlayerCheatsSequence(cheat, 0)) {
                    int at = start;
                    bool found = false;
                    for (int i = 0; i < 7; i++) {
                        if (!_globals.GetPlayerCheatsSequence(cheat, i) || i == 6) {
                            found = true;
                            break;
                        }
                        if (_globals.GetPlayerCheatsSequence(cheat, i) != mButtons[at])
                            break;
                        GetNextIndex(at);
                    }
                    if (found) {
                        toggled = true;
                        _globals.TogglePlayerCheat(cheat);
                    }
                }
            }
        }
    }
    if (toggled) {
        PurgeBtnMemory();
        return true;
    }
    GetNextIndex(mIndex);
    return false;
}
