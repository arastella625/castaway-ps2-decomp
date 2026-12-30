// A whole tile. The functions here call CTilePt's, which CTilePt.h has inline, so this file
// declares the class without the bodies and keeps that header out.
#define GAME_SIMULATOR_CORE_CTILEPT_H
#include "common/types.h"

class CTilePt {
public:
    s8 mX;     // 0x00
    s8 mY;     // 0x01
    s8 mLevel; // 0x02

    CTilePt(); // 0x248AC0
    CTilePt(const CTilePt &other); // 0x248AD0
    ~CTilePt(); // 0x248BE0
};

#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/ObjectManipulatorInline.h"
#include "game/simulator/core/cXObject.h"
#include "game/ui/core/CURTarget.h"
#include "game/ISimInstance.h"

// Inline for the constructor below; the copy is in ManipulatorSetup.cpp.
inline InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams::HutPlaceManipulatorParams()
    : mGUID(0), field_0x20(0), field_0x24(0), field_0x28(0), field_0x2c(1)
{
    field_0x0 = 9;
}

// Builds the hut where its placement object stands, when that is inside the lot and free.
void InteractorModule::HutPlaceManipulator::TryPlacingCurrentObject()
{
    PlacementObject &placement = mPlacement;
    cXObject *object = placement.GetObjectInHandInline();
    object->IsInWorldOutOfLine();
    if (object) {
        EVec2 arrow = CalculateArrowPos(object->GetISimInstance()->GetObCenter());
        object->Pickup();
        CTilePt tile(mParams.mTile);
        s16 direction = object->GetData(1);
        if (mParams.mHutIO->IsHutPlacementObjectInBounds(mParams.mRecipe, tile, direction) &&
            mParams.mHutIO->PlaceHutPlacementObject(mParams.mRecipe, tile, direction)) {
            mParams.mHutIO->DeleteHutPlacementObject();
            mParams.mHutIO->PlaceHut(mParams.mRecipe, tile, direction);
            if (mParams.mRecipe)
                delete mParams.mRecipe;
            mParams.mRecipe = 0;
            CallbackData data;
            data.field_0x10 = mParams.mGUID;
            data.mObject = object;
            NotifyClient(0, data, mParams);
            mTrackOverlap = 1;
            SetNewArrowPosition(arrow);
            CURTarget::Instance()->AddVisibilityRef(field_0x64,
                                                    "HutPlaceManipulator::TryPlacingCurrentObject");
            placement.Destroy();
            if (BlueprintInteractor::m_blueprintMode)
                ExitBlueprintMode();
        }
    }
}

// Last in this file and not in HutPlaceManipulator.cpp because the rebuild compares its float together with
// what follows it in the file's constants, which has to be zeros as in the game.
InteractorModule::HutPlaceManipulator::HutPlaceManipulator()
{
}
