#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"
#include "common/EGlobal.h"

// Puts the floor cursor's draw entry in the house's list for the painter's player.
void InteractorModule::InteractorVisualizer::PreDraw(FloorPainter &p)
{
    InteractorResourceSet *set = GetInteractorResourceSet(&p);
    if (set) {
        EOrderTableData *data = set->GetOrderTableData(0);
        if (data) {
            data->mPlayer = p.GetPlayerId();
            _globals.mHouse->InsertHouseObject(data);
        }
    }
}
