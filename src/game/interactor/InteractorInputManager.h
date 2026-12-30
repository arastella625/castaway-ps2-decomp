#ifndef GAME_INTERACTOR_INTERACTORINPUTMANAGER_H
#define GAME_INTERACTOR_INTERACTORINPUTMANAGER_H

#include "common/types.h"
#include "common/eastl.h"
#include "engine/manager/EControllerManager.h"
#include "engine/utility/EController.h"
#include "game/interactor/compact_map.h"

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

    // Wii: the map from a command to what gives it: whether that is a stick, and its ECTRL_CMD
    // or the stick and axis PackStickCommand made one number of.
    typedef eastl::pair<bool, int> CommandSource;
    typedef eastl::pair<InteractorCommand, CommandSource> CommandMapping;
    typedef simstd::compact_map<InteractorCommand, CommandSource, eastl::less<InteractorCommand>,
                                eastl::allocator> CommandMap;

    static int PackStickCommand(int stick, int axis) { return (stick << 16) | axis; }
    static void UnpackStickCommand(int command, int *stick, int *axis)
    {
        *stick = command >> 16;
        *axis = command & 0xffff;
    }

    // Wii: ButtonSemantic, a controller button and the command it gives.
    struct ButtonSemantic {
        int mCtrlCmd;                // 0x0  Wii ECTRL_CMD
        InteractorCommand mCommand;  // 0x4
    };
    // Wii: StickSemantic, the same for one axis of a stick.
    struct StickSemantic {
        s16 mStick;                  // 0x0  0 the left stick, 1 the right
        s16 mAxis;                   // 0x2
        InteractorCommand mCommand;  // 0x4
    };

    // Wii: InstanceData, one player's session (0x20 bytes: CloseSession indexes by player << 5).
    class InstanceData {
    public:
        CommandMap mCommands;     // 0x00
        int mFilter;              // 0x14  the controller filter OpenSession adds; -1 when closed
        Interactor *mInteractor;  // 0x18  Wii OpenSession stores it
        int field_0x1c;           // 0x1c  Wii OpenSession clears it

        // Wii: the two AddCommandMapping overloads, the second for a stick.
        void AddCommandMapping(InteractorCommand command, int ctrlCmd);        // 0x14F4C0
        void AddCommandMapping(InteractorCommand command, int stick, int axis); // 0x14F740

        // Wii: InstanceData::OpenSession, inlined where SimInteractor::OnStart calls the
        // manager's. Takes the controller's commands through a new filter.
        bool OpenSession(int player, Interactor *interactor, int buttonCount,
                         const ButtonSemantic *buttons, int stickCount, const StickSemantic *sticks,
                         const char *name, int priority)
        {
            field_0x1c = 0;
            mInteractor = interactor;
            EController *controller = _pCtrlMan->GetPlayerController();
            mFilter = controller->AddFilter(0, name ? name : "InteractorInputManager(UNKNOWN)", priority);
            for (int i = 0; i < buttonCount; i++) {
                AddCommandMapping(buttons[i].mCommand, buttons[i].mCtrlCmd);
                controller->AddCmdToFilter(mFilter, buttons[i].mCtrlCmd);
            }
            for (int i = 0; i < stickCount; i++) {
                AddCommandMapping(sticks[i].mCommand, sticks[i].mStick, sticks[i].mAxis);
                u32 cmds = 0xf00000;
                if (sticks[i].mStick == 0)
                    cmds = 0xf0000;
                controller->AddCmdToFilter(mFilter, cmds);
            }
            return true;
        }

        // Wii: InstanceData::CloseSession, inlined on PS2 (SocialModeInteractor::OnStop). The
        // map's clear is an erase of the whole range.
        void CloseSession()
        {
            if (mFilter != -1) {
                _pCtrlMan->GetPlayerController()->RemoveFilter(mFilter);
                mFilter = -1;
            }
            mCommands.clear();
            mInteractor = 0;
        }
        // The copy the destructor calls.
        void CloseSessionOutOfLine(); // 0x177678
        void Update(f32 seconds);     // 0x14F9C8

        InstanceData() : mFilter(-1), mInteractor(0), field_0x1c(0) {}
        ~InstanceData() { CloseSessionOutOfLine(); }
    };

    InstanceData *mInstances; // 0x00  an array, one per player
    int mCount;               // 0x04

    InteractorInputManager(int count) : mInstances(0), mCount(count) { mInstances = new InstanceData[count]; }
    ~InteractorInputManager()
    {
        delete[] mInstances;
        mInstances = 0;
    }

    // Wii: GetSessionData, inlined on PS2 (ClearCameraFilter): null when there are no sessions.
    InstanceData *GetSessionData(int player)
    {
        if (!mInstances)
            return 0;
        return &mInstances[player];
    }

    // Wii: OpenSession. SimInteractor::OnStart inlines it, FloorPainter::OnStart calls it.
    bool OpenSession(int player, Interactor *interactor, int buttonCount, const ButtonSemantic *buttons,
                     int stickCount, const StickSemantic *sticks, const char *name, int priority); // 0x177718
    bool OpenSessionInline(int player, Interactor *interactor, int buttonCount,
                           const ButtonSemantic *buttons, int stickCount, const StickSemantic *sticks,
                           const char *name, int priority)
    {
        return (player + mInstances)->OpenSession(player, interactor, buttonCount, buttons,
                                                          stickCount, sticks, name, priority);
    }

    // Wii: CloseSession(int), inlined on PS2. Index first: mInstances[player] adds the begin
    // pointer first, one word off in SocialModeInteractor::OnStop.
    void CloseSession(int player) { (player + mInstances)->CloseSession(); }
    // The out-of-line copy (0x177850), which FloorPainter::OnStop calls.
    void CloseSessionOutOfLine(int player);
};

}

#endif
