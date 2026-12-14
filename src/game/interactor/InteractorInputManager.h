#ifndef GAME_INTERACTOR_INTERACTORINPUTMANAGER_H
#define GAME_INTERACTOR_INTERACTORINPUTMANAGER_H

#include "common/types.h"
#include "common/eastl.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"

namespace InteractorModule {

class Interactor;

// Wii: InteractorInputManager, one input session per player: the interactor that has it, its
// controller filter and its command mapping. InteractorManager::s_pInputManager is the one
// instance.
class InteractorInputManager {
public:
    // Wii: InteractorCommand. 7 and 8 are the two analogue axes (Interactor::OnCommandUpdate).
    enum InteractorCommand {
        COMMAND_AXIS_0 = 7,
        COMMAND_AXIS_1 = 8
    };

    // One entry of the Wii's simstd::compact_map<InteractorCommand, pair<bool, ECTRL_CMD> >,
    // a sorted vector (12 bytes an entry on PS2, from CloseSession's loop).
    struct CommandMapping {
        InteractorCommand mCommand;  // 0x0
        int mIsStick;                // 0x4  Wii bool
        int mCtrlCmd;                // 0x8  ECTRL_CMD
    };

    // Wii: InstanceData, one player's session (0x20 bytes: CloseSession indexes by player << 5).
    class InstanceData {
    public:
        eastl::vector<CommandMapping, eastl::allocator> mCommands; // 0x00  Wii compact_map
        int field_0x10;           // 0x10
        int mFilter;              // 0x14  the controller filter OpenSession adds; -1 when closed
        Interactor *mInteractor;  // 0x18  Wii OpenSession stores it
        int field_0x1c;           // 0x1c  Wii OpenSession clears it

        // Wii: InstanceData::CloseSession, inlined on PS2 (SocialModeInteractor::OnStop). The
        // map's clear is an erase of the whole range.
        void CloseSession()
        {
            if (mFilter != -1) {
                _pCtrlMan->GetPlayerController()->RemoveFilter(mFilter);
                mFilter = -1;
            }
            mCommands.erase(mCommands.begin(), mCommands.end());
            mInteractor = 0;
        }
    };

    eastl::vector<InstanceData, eastl::allocator> mInstances; // 0x00  one per player

    // Wii: GetSessionData, inlined on PS2 (ClearCameraFilter): null when there are no sessions.
    InstanceData *GetSessionData(int player)
    {
        if (!mInstances.mpBegin)
            return 0;
        return &mInstances[player];
    }

    // Wii: CloseSession(int), inlined on PS2. Index first: mInstances[player] adds the begin
    // pointer first, one word off in SocialModeInteractor::OnStop.
    void CloseSession(int player) { (player + mInstances.begin())->CloseSession(); }
    // The out-of-line copy (0x177850), which FloorPainter::OnStop calls.
    void CloseSessionOutOfLine(int player);
};

}

#endif
