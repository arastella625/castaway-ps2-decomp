#include "game/interactor/FloorPainter.h"
#include "game/interactor/InteractorVisualizer.h"
#include "game/interactor/InteractorManager.h"

// Wii: GetSingleton()->GetVisualizer()->DestroyResources(*this). Here both calls stay out of
// line, unlike the other interactors' (the Wii unity file has this code before them).
void InteractorModule::FloorPainter::OnDestroy()
{
    InteractorManager::GetVisualizerOutOfLine()->DestroyResources(*this);
    delete[] mTiles;
    mTiles = 0;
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
