#include "game/ui/targets/cas/CASTargetTSC6.h"
#include "common/EGlobal.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"

CASTargetTSC6::CASTargetTSC6(bool a)
    : mScreen((UIScreenID)0), mUnloadingScreen((UIScreenID)0), field_0x98(0), field_0x9c(0), field_0xa0(0),
      field_0xa4(0), field_0xa8(static_cast<const eastl::allocator &>(eastl::allocator())), field_0xb8(0), mSimStates(0), mRenderers(0), mFlags(0), mSlot(0), mScene(0),
      field_0x168(0), mNpcEditor(0),
      mPreviousStates(static_cast<const eastl::allocator &>(eastl::allocator())), mKeyboard(0), mPersonalTarget(0), field_0x394(0), mGridTarget(0),
      mLastMorphScale(0.0f), mArrowStep(0)
{
    mDyeCounts[9] = 0;
    field_0x410 = 0;
    _globals.mTransitionType = 2;
    mSimStates = new CasSimState *[NghResFile::GetNumSimsPerFamily()];
    memset(mSimStates, 0, sizeof(mSimStates));
    mRenderers = new CasSimRenderer *[NghResFile::GetNumSimsPerFamily()];
    memset(mRenderers, 0, sizeof(mRenderers));
    mFlags.setFlag(10, true);
    mFlags.setFlag(11, true);
    mFlags.setFlag(10, true);
    mButtonFilter = 0;
    UI_OBJECT_FUNCTORS(CASTargetTSC6);
    mBankName = "CASTargetTSC6";
    UIObjectBaseInit();
    InstallUpdate((UIUpdateTable::UpdateTablePriority)0x4B);
    InstallCMUFlashCommands();
    InstallSetVariableCommand("K2Y_done");
    InitializeToScreen(mCurrentState, (eScreenName)0);
    mFlags.clearMask(0x3ff);
    Init(a);
}

#ifdef NON_MATCHING
// CASTargetTSC6::ChangeToSelectedArchetype, 5 of 288 words: the order of Format's arguments and one register after it. EString::Format
// returns its text (it ends with lw $v0, 0($s2)), and EString.h declares it void; with
// `const char *Format(...)` there, this matches and so do the other callers.
#include "engine/manager/EDatasetManager.h"
#include "game/cas/CasEvents.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/CasUtils.h"
#include "game/ui/targets/cas/CASArchetypeTarget.h"

inline CasSimDescription::~CasSimDescription()
{
}

inline CasEventInitCharacter::~CasEventInitCharacter()
{
}

// The event keeps its own copy of the Sim.
inline CasEventInitCharacter::CasEventInitCharacter(CasSimDescription &description, bool render, int id, bool block)
    : mSimDescription(0), mRenderCharacter(render), mId(id), mBlockOnLoad(block)
{
    SetCategory(CATEGORY_INIT_CHARACTER);
    mSimDescription = new CasSimDescription(description);
}

// CASTargetTSC6Screens.cpp has this as a function.
inline void CASTargetTSC6::OverlayNewFlashScreenHidePrevious(eScreenName screen, u32 selected)
{
    CASUIScreenState state;
    state.mScreenID = screen;
    state.mScreen = selected;
    state.field_0x0 = BuildButtonString(screen, state.mScreenName, (eCASMenuButtons *)state.mButtons);
    mPreviousStates.push_back(mCurrentState);
    mCurrentState = state;
    HideFlashUIScreen();
}

// The player took an archetype: the Sim gets its costume and the main screen comes back. The
// dataset is loaded and dropped again, which leaves it cached for the events that follow.
void CASTargetTSC6::ChangeToSelectedArchetype()
{
    if (field_0x394) {
        CasSimDescription &stored = field_0x394->GetStoredSimDescription();
        Sim::eArchetype archetype = field_0x394->GetSelectedArchetype();
        EString costume = CasUtils::GetArchetypeCostumeName(archetype);
        EString dataset;
        dataset.Format("%s_%s", stored.GetTypeCode(), costume.c_str());
        EResource *resource = _datasetman.AddRef(dataset.c_str(), 0, 0);
        if (resource)
            _datasetman.DelRef(resource, (EResourceManager::DelRefMode)0);
        if (costume.c_str()[0]) {
            CasSimDescription description(stored);
            description.ChangeToCostume(costume.c_str());
            description.archetype = archetype;
            GetMediator()->PostEvent(CasEventInitCharacter(description, true, 0, false));
        }
        delete field_0x394;
        field_0x394 = 0;
        OverlayNewFlashScreenHidePrevious(SCREEN_MAIN, 0);
        RefreshCurrentScreen();
    }
}
#endif
