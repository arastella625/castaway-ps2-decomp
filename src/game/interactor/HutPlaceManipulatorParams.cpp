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
#include "game/simulator/core/cXObject.h"
#include "game/ui/core/CURTarget.h"
#include "game/ISimInstance.h"

InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams::HutPlaceManipulatorParams()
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
        CTilePt tile(*(const CTilePt *)mTile);
        s16 direction = object->GetData(1);
        if (mHutIO->IsHutPlacementObjectInBounds(mRecipe, tile, direction) &&
            mHutIO->PlaceHutPlacementObject(mRecipe, tile, direction)) {
            mHutIO->DeleteHutPlacementObject();
            mHutIO->PlaceHut(mRecipe, tile, direction);
            if (mRecipe)
                delete mRecipe;
            mRecipe = 0;
            CallbackData data;
            data.field_0x10 = field_0x20c;
            data.mObject = object;
            NotifyClient(0, data, *(InteractorParams *)mParams);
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
