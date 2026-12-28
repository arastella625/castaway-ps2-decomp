#include "AptCharacterInst.h"

// One batch of an Apt shape's triangles, and the shape. Wii: AptAuxUnit; the rest is ours.
struct AptAuxUnit {
    int mType; // 0x0  1 for one colour, 4 and 5 for a texture
};
struct AptAuxShape {
    u32 pad_0x0;
    int mNumUnits;       // 0x4
    AptAuxUnit **mUnits; // 0x8
};

// Wii's names.
void DrawTriSolid(const AptAuxUnit *unit, AptMaskRenderOperation operation);  // 0x302478
void DrawTriTiledClipped(AptAuxUnit *unit, AptMaskRenderOperation operation); // 0x302838

void drawRenderingUnit(void *shape, AptMaskRenderOperation operation)
{
    AptAuxShape *units = (AptAuxShape *)shape;
    for (int i = 0; i < units->mNumUnits; i++) {
        AptAuxUnit *unit = units->mUnits[i];
        switch (unit->mType) {
        case 1:
            DrawTriSolid(unit, operation);
            break;
        case 4:
        case 5:
            DrawTriTiledClipped(unit, operation);
            break;
        case 6:
            break;
        }
    }
}
