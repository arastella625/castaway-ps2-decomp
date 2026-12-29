// CTilePt's members are called here, not inlined.
#define CTILEPT_DECLARE_ONLY
#include "game/ui/targets/s2c/PCTTarget.h"
#include "common/StringFunctions.h"
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/InteractorManager.h"
#include "game/interactor/PlaceManipulator.h"
#include "game/ui/targets/s2c/BBHTarget.h"

// Its own file, for its jump tables.

void SetUIStatusText(const char *format, ...); // 0x32BD38, as in PCTTarget.cpp

// Takes what the cell sells in hand.
bool PCTTarget::enter_place_mode(cCellInfo *cell)
{
    bool started;
    SetUIStatusText(0);
    if (!cell)
        return false;
    if (mBBH) {
        mBBH->ShowBuildBuyHUDInline();
        mBBH->SetSellingPigInline(false);
    }
    mPrice = cell->GetPriceInline();
    mShader = cell->mIconShader;
    UISimulatorSupport::play_sound(0x374BDCEA);
    switch (cell->mType) {
    case PCT_OBJECT: {
        if (mBBH) {
            BBHPriceInfo info(cell->GetPriceInline(), 0, true);
            mBBH->SetCurrentPriceAndShaderID(&info, cell->mIconShader);
            mBBH->SetBBHModeInline(0);
        }
        InteractorModule::PlaceManipulator::PlaceManipulatorParams params;
        params.mPlayer = 0;
        params.mFireMarshall = &mFireMarshall;
        params.mCallback = (void (*)(InteractorModule::Interactor::CallbackData &))static_PlaceManipulatorCallback;
        params.mUserData = (int)this;
        params.mGUID = ((ObjSelector *)cell->mData)->GetGUID();
        params.field_0x20 = 0;
        started = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
        return started;
    }
    case PCT_HUT: {
        if (mBBH) {
            BBHPriceInfo info(cell->GetPriceInline(), 0, true);
            mBBH->SetCurrentPriceAndShaderID(&info, cell->mIconShader);
            mBBH->SetBBHModeInline(1);
        }
        InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams params;
        params.mPlayer = 0;
        params.mFireMarshall = &mFireMarshall;
        params.mCallback =
            (void (*)(InteractorModule::Interactor::CallbackData &))static_HutPlaceManipulatorCallback;
        params.mUserData = (int)this;
        params.mGUID = ((ObjSelector *)cell->mData)->GetGUID();
        params.field_0x20 = 0;
        started = InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
        return started;
    }
    case PCT_FENCE:
        return enter_wall_mode(cell, true);
    case PCT_WALLPAPER:
        return enter_wallpaper_mode(cell, true);
    case PCT_FLOOR:
        return enter_floor_mode(cell, true);
    }
    return false;
}
