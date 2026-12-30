#ifndef ENGINE_GRAPHICS_EQUADTREE_H
#define ENGINE_GRAPHICS_EQUADTREE_H

#pragma interface

#include "base/core/TArray.h"
#include "common/EBound3.h"
#include "common/EVec3.h"

class E3DWindow;
class ESubModelShader;

// Wii: EQuadTree, the boxes of a level's floor cut in four again and again, down to one shader to a
// leaf. A ray cast and the drawing test the boxes before a submodel's triangles. PS2 vtable
// 0x500960. The method names are Wii's, the field names ours.
class EQuadTree {
public:
    enum eQuadrants { QUADRANT_0, QUADRANT_1, QUADRANT_2, QUADRANT_3 };

    EBound3 mBox;             // 0x00
    EBound3 mActualBox;       // 0x18  what the shaders below really cover
    ESubModelShader *mShader; // 0x30  a leaf's; null above
    EQuadTree *mParent;       // 0x34
    EQuadTree *mChildren[4];  // 0x38
    u32 mDepth;               // 0x48  0 for the root
    eQuadrants mQuadrant;     // 0x4C  which of its parent's quarters it is
    // vptr 0x50

    static f32 kActualBBZHeight; // 0x49FE54  50

    EQuadTree(EQuadTree *parent, eQuadrants quadrant);  // 0x400160
    EQuadTree(const EVec3 &min, const EVec3 &max);      // 0x4002B8
    virtual ~EQuadTree();                               // 0x40BE70

    // Whether that box holds the point, seen from above. Our name.
    bool ActualBoxContains(const EVec3 &point) const
    {
        return mActualBox.mMin.x <= point.x && point.x <= mActualBox.mMax.x && mActualBox.mMin.y <= point.y &&
               point.y <= mActualBox.mMax.y;
    }

    EBound3 GetChildBoundingBox(eQuadrants quadrant);   // 0x400410
    void SetupBoundingBoxFromParent(eQuadrants quadrant); // 0x4005B0
    void SetQuadTreeSMS(ESubModelShader *shader);       // 0x400720
    void SetActualBoundingBoxFromSMS();                 // 0x400840
    // The box at that depth that holds the middle of `box`, made if it is not there.
    EQuadTree *ComputeParentForSMS(EBound3 &box, u32 depth); // 0x400978
    // The shaders whose boxes hold the point, seen from above.
    void GetSMSListForRayIntersection(EVec3 from, TArray<ESubModelShader *, TArrayDefaultAllocator> &list); // 0x400C58
    void UpdateActualBoundingBox();                     // 0x40BF28
    // The indices of the shaders in view; the second only of those in `wanted`, with their middles.
    void GetSMSListForFrustumVisibility(E3DWindow *window, TArray<u32, TArrayDefaultAllocator> &list); // 0x40BFB8
    void GetSMSListForFrustumVisibility(E3DWindow *window, TArray<u32, TArrayDefaultAllocator> &list,
                                        TArray<u32, TArrayDefaultAllocator> &wanted,
                                        TArray<EVec3, TArrayDefaultAllocator> &centers); // 0x40C070
};
STATIC_ASSERT(EQuadTree_size, sizeof(EQuadTree) == 0x54);

#endif
