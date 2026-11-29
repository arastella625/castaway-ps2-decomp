#include "game/interactor/WallManipulator.h"
#include "game/interactor/InteractorVisualizer.h"

// Wii: mode 2 only in buy mode (IsBuyMode); PS2 has no such test.
// NON_MATCHING: 4 of 8 words. The game branches (andi, bnez with li 2 in the delay slot,
// move 0); every spelling tried compiles to the branch-free (flags >> 6) & 2: if/return,
// !test first, ternary, local, switch, bitfield, bool local, an inline IsBuyMode() ? 2 : 0,
// short, char and enum returns. Only a float return keeps the branch.
#ifdef NON_MATCHING
int InteractorModule::WallManipulator::GetTexGenMode()
{
    if (mFlags & 0x80)
        return 2;
    return 0;
}
#endif

void InteractorModule::WallManipulator::Draw(InteractorVisualizer &visualizer)
{
    visualizer.Draw(*this);
}
