// The game calls CTilePt's copies in the params' assignment.
#define CTILEPT_DECLARE_ONLY
#include "game/interactor/HutPlaceManipulator.h"
#include "game/interactor/CreateObject.h"
#include "game/ui/targets/tsc5/UISimulatorSupport.h"

// PlacementObject::CreateNewPlacementObjectFromGuid, which StartPlacement has inlined.
static inline int CreateFromGuid(InteractorModule::PlacementObject *p, u32 guid, u8 color)
{
    if (p->mObject || UISimulatorSupport::FireMarshall::GetCompositeFireValue(true) > 1.0f)
        return 0;
    p->mObject = InteractorModule::CreateObjectFromGUIDInline(guid);
    if (p->mObject) {
        p->SetObjectColor(p->mObject, color);
        p->CreateGridObject(p->mObject->GetLocationRef(), p->mObject);
        p->mDrawTile = p->mObject->GetLocationRef();
    }
    return p->mObject != 0;
}

// Puts the hut's object in hand, turned as the params ask, and reads the recipe to build from.
void InteractorModule::HutPlaceManipulator::StartPlacement(const HutPlaceManipulatorParams *params)
{
    if (params) {
        mParams = *params;
        if (CreateFromGuid(&mPlacement, mParams.mGUID, mParams.field_0x20)) {
            if (mParams.field_0x24) {
                cXObject *object = mPlacement.GetObjectInHandInline();
                if (object) {
                    for (u32 i = 0; i < 4; i++) {
                        if (object->GetData(1) == mParams.field_0x28)
                            break;
                        mPlacement.Rotate(0);
                    }
                }
            }
            mTrackOverlap = 0;
        }
        mParams.mHutIO = new HUTIO();
        mParams.mRecipe = new HutRecipe();
        mParams.mHutIO->ReadHutRecipe(mParams.mRecipe, mParams.mBlueprint);
        mParams.mHutIO->MakeHutPlacementObject(mParams.mRecipe);
    }
}
