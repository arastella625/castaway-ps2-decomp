#ifndef GAME_STATEMACHINE_MUSTATEMACHINE_H
#define GAME_STATEMACHINE_MUSTATEMACHINE_H

#pragma interface

#include "game/statemachine/StateMachine.h"

// Wii: MUStateMachine, the memory-unit (save and load) machine. A state asks for an operation
// with MURequest and polls MUPollForResult until the result names its request.
// PS2 vtable 0x4BF698.
class MUStateMachine : public StateMachine {
public:
    // Wii: eMURequest. ChangeHouseSaveHouse asks for 2; MURequest takes only 1 and 2.
    enum eMURequest {
        MU_REQUEST_NONE = 0
    };

    MUStateMachine(int id, int machineId) : StateMachine(id, machineId) {} // inlined on PS2
    virtual ~MUStateMachine();
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float seconds);
    virtual void Draw(ERC *erc);

    static int MURequest(eMURequest request);
    static int MUPollForResult(eMURequest request);

    static int m_result;          // 0x50A6FC
    static int m_pendingRequest;  // 0x50A700
    static int m_resultRequest;   // 0x50A704
};

#endif
