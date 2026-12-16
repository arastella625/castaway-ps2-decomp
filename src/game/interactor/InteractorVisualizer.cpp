#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/FloorPainter.h"
#include "common/EGlobal.h"
#include "game/interactor/InteractorManager.h"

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

InteractorModule::InteractorVisualizer::~InteractorVisualizer()
{
}

void InteractorModule::InteractorVisualizer::Initialize()
{
    for (int i = 0; i < 2; i++) {
        if (!mOrderData[i])
            mOrderData[i] = new EOrderTableData;
        mOrderData[i]->field_0x18 = 0;
        mOrderData[i]->field_0x1c = 0;
        mOrderData[i]->field_0x20 = 0;
        mOrderData[i]->mPlayer = 0;
        mOrderData[i]->field_0x30[0] = 0;
        mOrderData[i]->mPos = 0;
        mOrderData[i]->mCallback = InteractorOrderTableCallback;
    }
}

void InteractorModule::InteractorVisualizer::Shutdown()
{
    delete mOrderData[0];
    mOrderData[0] = 0;
    delete mOrderData[1];
    mOrderData[1] = 0;
}

void InteractorModule::InteractorVisualizer::SetupDrawCallback(EHouse *house, int player)
{
    Interactor *interactor = InteractorManager::GetSingletonInline()->GetPlayerInteractorInline(player, -1);
    if (interactor)
        interactor->PreDraw(*this);
}

void InteractorModule::InteractorVisualizer::DrawBPVisuals(ERC *rc, Interactor &i)
{
    DrawBPGrid(rc, i);
    DrawBPWallCaps(rc, i);
}
