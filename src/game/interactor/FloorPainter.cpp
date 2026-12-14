#include "game/interactor/FloorPainter.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorInputManager.h"
#include "game/simulator/core/FixedWorld.h"
#include "game/ui/core/CURTarget.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "game/GameData.h"
#include "common/EGlobal.h"
#include "common/Vector.h"

// Wii: GetSingleton()->GetVisualizer()->DestroyResources(*this). Here both calls stay out of
// line, unlike the other interactors' (the Wii unity file has this code before them).
void InteractorModule::FloorPainter::OnDestroy()
{
    InteractorManager::GetVisualizerOutOfLine()->DestroyResources(*this);
    delete[] mTiles;
    mTiles = 0;
}

// One tile slot per floor in the floor set; OnDestroy frees them.
void InteractorModule::FloorPainter::OnCreate()
{
    InteractorManager::GetVisualizerOutOfLine()->CreateResources(*this);
    mExtents.x = 1.0f;
    mExtents.y = 0.1f;
    mTiles = new FloorTile *[_globals.mFloorSet->size()];
}

// The Wii body, with the input manager, the session close and the camera filter as real
// calls, unlike WallManipulator::OnStop.
void InteractorModule::FloorPainter::OnStop()
{
    if (GetFixedWorld())
        GetFixedWorld()->DestroyFloorUndoBuffer();
    if (BlueprintInteractor::m_blueprintMode)
        SetBlueprintModeInteractorChanging();
    ClearCameraFilter(mPlayer);
    InteractorManager::GetInputManagerOutOfLine()->CloseSessionOutOfLine(mPlayer);
    InteractorResourceSet *set = InteractorManager::GetVisualizerOutOfLine()->GetInteractorResourceSet(this);
    if (set) {
        set->RemoveShader(mParams.mShader->mShaderId);
        CURTarget::Instance()->DelVisibilityRef(field_0x64, "FloorPainter::OnStop");
    }
}

void InteractorModule::FloorPainter::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.PreDraw(*this);
}

void InteractorModule::FloorPainter::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}

// The Wii build also takes commands 0x1D and 0x1E.
void InteractorModule::FloorPainter::OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 7:
        mAxis[0].x = value;
        break;
    case 8:
        mAxis[0].y = value;
        break;
    case 15:
        mAxis[1].x = value;
        break;
    case 16:
        mAxis[1].y = value;
        break;
    }
}

// In blueprint mode the direction commands move the cursor twenty units a repeat.
void InteractorModule::FloorPainter::OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value)
{
    switch (command) {
    case 9:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].y = 20.0f;
        break;
    case 10:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].y = -20.0f;
        break;
    case 11:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].x = -20.0f;
        break;
    case 12:
        if (BlueprintInteractor::m_blueprintMode)
            mAxis[0].x = 20.0f;
        break;
    }
}

InteractorModule::FloorPainter::FloorPainterParams::FloorPainterParams()
{
    field_0x0 = 6;
    mCount = 0;
    mStock = 0;
    mPlaceMode = 0;
    mShader = 0;
    field_0x18 = 0;
}

// How many tiles the household can pay for; without a limit with the free-build cheat on.
int InteractorModule::FloorPainter::CalculateAvailableItemCount(int price)
{
    if (!_globals.mEnableFreeItems) {
        int funds = GetSimulatorFunds();
        if (price)
            return funds / price;
    }
    return 0x7fffffff;
}

void InteractorModule::FloorPainter::SendBuildItemCountChangeEvent(int count)
{
    CallbackData data;
    data.mRemoveMode = IsInRemoveMode();
    data.mArmed = IsArmed();
    data.mCount = count;
    data.mStock = mParams.mStock;
    NotifyClient(6, data, mParams);
}

bool InteractorModule::FloorPainter::IsInRemoveMode()
{
    return mParams.mPlaceMode == 0;
}

bool InteractorModule::FloorPainter::IsArmed()
{
    return (mState & 3) != 0;
}

// The tiles taken up go on the stock list, one entry per floor pattern.
void InteractorModule::FloorPainter::UpdateStockChanges(int *used, int count)
{
    for (int i = 0; i < count; i++) {
        if (used[i] > 0) {
            InvStock stock;
            stock.mIndex = i;
            stock.mCount = used[i];
            if (mParams.mStock)
                mParams.mStock->push_back(stock);
        }
    }
}

void InteractorModule::FloorPainter::GetSelectedRectPoints(int &top, int &left, int &bottom, int &right)
{
    top = (int)(mAnchor.y <? mSnapPos.y);
    left = (int)(mAnchor.x <? mSnapPos.x);
    bottom = (int)(mAnchor.y >? mSnapPos.y);
    right = (int)(mAnchor.x >? mSnapPos.x);
}

// Asks the client for the other tool.
void InteractorModule::FloorPainter::SwapTools()
{
    CallbackData data;
    data.mRemoveMode = IsInRemoveModeInline();
    data.mStock = mParams.mStock;
    NotifyClient(5, data, mParams);
    UISimulatorSupport::play_sound(0x64AC15);
}

// Letting go of the first command ends a fill: the stock list is emptied.
void InteractorModule::FloorPainter::OnCommandReleased(InteractorInputManager::InteractorCommand command)
{
    switch (command) {
    case 7:
        mAxis[0].x = 0.0f;
        break;
    case 8:
        mAxis[0].y = 0.0f;
        break;
    case 15:
        mAxis[1].x = 0.0f;
        break;
    case 16:
        mAxis[1].y = 0.0f;
        break;
    case 3:
        if ((mState >> 1) & 1) {
            mState = 0;
            if (mParams.mStock)
                mParams.mStock->clear();
        }
        break;
    }
}
