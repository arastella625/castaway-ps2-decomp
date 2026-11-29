#include "game/interactor/FloorPainter.h"
#include "game/interactor/InteractorVisualizer.h"

void InteractorModule::FloorPainter::PreDraw(InteractorVisualizer &visualizer)
{
    visualizer.PreDraw(*this);
}

void InteractorModule::FloorPainter::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}
