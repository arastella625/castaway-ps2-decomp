#include "game/interactor/DirectInteractor.h"
#include "game/GameData.h"
#include "game/PlumbBob.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core2/cXPerson.h"
#include "common/EGlobal.h"

// FloorPainter's shape: both calls stay out of line.
void InteractorModule::DirectInteractor::OnCreate()
{
    InteractorManager::GetVisualizerOutOfLine()->CreateResources(*this);
}

void InteractorModule::DirectInteractor::OnDestroy()
{
    InteractorManager::GetVisualizerOutOfLine()->DestroyResources(*this);
}

// SimInteractor::OnStop with the flag cleared instead of set, and the session closed through
// the out-of-line copies.
void InteractorModule::DirectInteractor::OnStop()
{
    _globals.field_0x170[mPlayer] = 0;
    InteractorManager::GetInputManagerOutOfLine()->CloseSessionOutOfLine(mPlayer);
    mPlumbBob = PlumbBob::GetPlumbob();
    if (mPlumbBob)
        mPlumbBob->SetState(3);
}

// Wii: the cursor sits on the plumb bob when there is one (PhysicsGetPos, inlined).
void InteractorModule::DirectInteractor::GetInteractorInfo(InteractorInfo &info)
{
    PlumbBob *bob = mPlumbBob;
    if (bob) {
        info.x = bob->mPos.x;
        info.y = bob->mPos.y;
    }
    info.extents = mExtents;
}

void InteractorModule::DirectInteractor::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.PreDraw(*this);
}

void InteractorModule::DirectInteractor::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

void InteractorModule::DirectInteractor::ResetInputState()
{
    Interactor::ResetInputState();
    field_0x30 = 0;
}

float InteractorModule::DirectInteractor::GetSelectionRadius()
{
    return 1.0f;
}

void InteractorModule::DirectInteractor::StopInObjectMenu()
{
    mInObjectMenu = 0;
    if (_gd.mHudTarget)
        _gd.mHudTarget->CloseMenu(false);
}

// Wii: the action goes to its own Sim's queue; there is no test of the person.
int InteractorModule::DirectInteractor::ChooseAction(Interaction *action)
{
    mInObjectMenu = 0;
    if (!action)
        return 0;
    return ((cXPerson *)action->GetPerson())->AddAction(action);
}

// Autonomy takes over the Sim, so the HUD's open menu closes.
void InteractorModule::DirectInteractor::SetAutonomous()
{
    mAutonomous = 1;
    if (_gd.mHudTarget)
        _gd.mHudTarget->CloseMenu(false);
}
