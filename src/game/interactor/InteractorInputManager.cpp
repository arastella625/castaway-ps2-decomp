#include "game/interactor/InteractorInputManager.h"

#include "common/EGlobal.h"
#include "game/interactor/Interactor.h"

f32 CallFabsf(f32 x) __asm__("fabsf"); // so that it is a call

// Wii: CloseSession(int). The other interactors inline it; this is the copy they don't use.
void InteractorModule::InteractorInputManager::CloseSessionOutOfLine(int player)
{
    (player + mInstances)->CloseSession();
}

bool InteractorModule::InteractorInputManager::OpenSession(int player, Interactor *interactor, int buttonCount,
                                                           const ButtonSemantic *buttons, int stickCount,
                                                           const StickSemantic *sticks, const char *name,
                                                           int priority)
{
    return OpenSessionInline(player, interactor, buttonCount, buttons, stickCount, sticks, name, priority);
}

void InteractorModule::InteractorInputManager::InstanceData::CloseSessionOutOfLine()
{
    CloseSession();
}

// Wii: both, the second for a stick.
void InteractorModule::InteractorInputManager::InstanceData::AddCommandMapping(InteractorCommand command, int ctrlCmd)
{
    mCommands.insert(eastl::make_pair(command, eastl::make_pair(false, ctrlCmd)));
}

void InteractorModule::InteractorInputManager::InstanceData::AddCommandMapping(InteractorCommand command, int stick,
                                                                               int axis)
{
    mCommands.insert(eastl::make_pair(command, eastl::make_pair(true, PackStickCommand(stick, axis))));
}

// Sends the interactor every command whose button or stick changed, from the 15th frame of the
// session on, and counts the time without input.
void InteractorModule::InteractorInputManager::InstanceData::Update(f32 seconds)
{
    if (mInteractor && field_0x1c++ >= 15) {
        EController *controller = _pCtrlMan->GetPlayerController();
        for (CommandMap::iterator it = mCommands.begin(); it != mCommands.end(); ++it) {
            bool isStick = it->second.first;
            int source = it->second.second;
            InteractorCommand command = it->first;
            if (isStick) {
                int stick;
                int axis;
                UnpackStickCommand(source, &stick, &axis);
                f32 last = controller->GetLastStick(stick, axis, mFilter);
                f32 now = controller->GetStick(stick, axis, mFilter);
                if (CallFabsf(last - now) > 0.1f) {
                    if (CallFabsf(now) <= 0.1f)
                        mInteractor->OnCommandReleased(command);
                    else if (CallFabsf(last) > 0.1f)
                        mInteractor->OnCommandUpdate(command, now);
                    else
                        mInteractor->OnCommandPressed(command, now);
                } else {
                    if (CallFabsf(now) > 0.1f)
                        mInteractor->OnCommandUpdate(command, now);
                    else
                        mInteractor->OnCommandReleased(command);
                }
            } else {
                if (controller->GetCmdPressed(source, mFilter))
                    mInteractor->OnCommandPressed(command, 1.0f);
                else if (controller->GetCmdReleased(source, mFilter))
                    mInteractor->OnCommandReleased(command);
                else if (controller->GetCmdRepeat(source, mFilter))
                    mInteractor->OnCommandRepeated(command, 1.0f);
            }
        }
        if (!_globals.mSequenceLots
            && (controller->StickMoved(0, 0.1f, 0xffffffff) || controller->StickMoved(1, 0.1f, 0xffffffff)
                || controller->GetBtnResultAny(controller->GetBtnDownMask(0xffffffff), false, 0xffffffff)))
            mInteractor->ResetIdleTime();
        else
            mInteractor->AddIdleTime(seconds);
    }
}
