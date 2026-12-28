#include "game/statemachine/TheSimsStateMachine.h"
#include "common/EGlobal.h"
#include "game/statemachine/InLevelCreateASimState.h"
#include "game/statemachine/InLevelStoryState.h"
#include "game/statemachine/LiveModeChangeHouseStateMachine.h"
#include "game/statemachine/LiveModeInitState.h"
#include "game/statemachine/NeighborhoodState.h"
#include "game/statemachine/PreGameCreateAFamilyState.h"
#include "game/statemachine/PreGameSetupState.h"
#include "game/statemachine/PreGameState.h"
#include "game/statemachine/TheSimsEAMovieState.h"
#include "game/statemachine/TheSimsEnterMainMenuState.h"
#include "game/statemachine/TheSimsMainMenuState.h"
#include "game/statemachine/TheSimsMaxisLogoState.h"
#include "game/statemachine/TheSimsMemCardCheckState.h"
#include "game/statemachine/TheSimsNGCLicenseState.h"
#include "game/statemachine/TheSimsSimsIntroMovieState.h"
#include "game/statemachine/TheSimsStartScreenStateMachine.h"
#include "game/statemachine/TheSimsWiiNunchuckRequiredState.h"
#include "game/statemachine/UrbzModeNewGameState.h"

// Wii: StateMachine::Startup (empty) first, and a health warning state before the others. The
// numbers are the states' ids; the game starts in state 1.
void TheSimsStateMachine::Startup()
{
    AddState(new TheSimsWiiNunchuckRequiredState);
    AddState(new TheSimsNGCLicenseState);
    AddState(new TheSimsMemCardCheckState);
    AddState(new TheSimsEAMovieState);
    AddState(new TheSimsMaxisLogoState);
    AddState(new TheSimsSimsIntroMovieState);
    AddState(new TheSimsStartScreenStateMachine(7, 0x53545254));
    AddState(new TheSimsEnterMainMenuState);
    AddState(new TheSimsMainMenuState(9));
    AddState(new PreGameState(10));
    AddState(new PreGameSetupState(12));
    AddState(new NeighborhoodState(16));
    AddState(new PreGameCreateAFamilyState(11));
    AddState(new InLevelStoryState(13));
    AddState(new UrbzModeNewGameState(17));
    AddState(new LiveModeInitState(18));
    AddState(new LiveModeChangeHouseStateMachine(19, 0x43484E47));
    AddState(new InLevelCreateASimState(14));
    _globals.SetupSubstitutionStrings();
    _globals.SetListenFlag(false);
    StateMachineState *state = FindStateById(1);
    if (state)
        mStatus.SetNextState(state, 0.0f);
}
