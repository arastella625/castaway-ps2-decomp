#ifndef GAME_INTERACTOR_INTERACTORVISUALIZER_H
#define GAME_INTERACTOR_INTERACTORVISUALIZER_H

namespace InteractorModule {

class Interactor;
class FloorPainter;
class ObjectManipulator;
class SimInteractor;
class WallManipulator;

// Wii: InteractorVisualizer, which draws every interactor's cursor and previews. The
// interactors' PreDraw and Draw pass themselves to the overload for their class.
class InteractorVisualizer {
public:
    void CreateResources(ObjectManipulator &m);     // 0x158380
    // Both ObjectManipulator::OnDestroy and SimInteractor::OnDestroy call this one address,
    // so it takes the base: Wii's DestroyResourceSet(Interactor &).
    void DestroyResourceSet(Interactor &i);         // 0x159ED0
    void PreDraw(FloorPainter &p);                  // 0x1787A8
    void Draw(FloorPainter &p);                     // 0x1549B0
    void Draw(WallManipulator &m);                  // 0x156D90
    void Draw(ObjectManipulator &m);                // 0x159158
    void Draw(SimInteractor &s);                    // 0x159270
};

}

#endif
