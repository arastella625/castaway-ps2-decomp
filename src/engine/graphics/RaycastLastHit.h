#ifndef ENGINE_GRAPHICS_RAYCASTLASTHIT_H
#define ENGINE_GRAPHICS_RAYCASTLASTHIT_H

#include "common/types.h"
#include "common/EVec3.h"

class ERLevel;

// Wii: RaycastLastHit, where the last ray cast against the level's meshes hit; the next one tries
// that place first. 0x30 bytes on PS2, the room CollisionMap::m_lastHit has.
class RaycastLastHit {
public:
    u32 mModelID;  // 0x00  FindOuterLotInteresection resets the hit when the model isn't this one
    int mInstance; // 0x04  which outer lot instance, -1 for none. Names ours from here on
    int mSubModel; // 0x08  -1 for none, and the next two
    int mShader;   // 0x0c
    int mStrip;    // 0x10
    int mVertex;   // 0x14  the triangle's last
    int mTimesDelayed; // 0x18  FindOuterLotIntersectionDown: the asks since the last ray
    u32 mSurface;  // 0x1c  that vertex's flags. Low four bits: the ground's kind, as in SAnimator2;
                   //       0x10: routable
    EVec3 mPosition; // 0x20  the last hit; z is FLT_MAX for none
    bool mValid;   // 0x2c  Wii: Invalidate clears it. Name ours

    RaycastLastHit(); // 0x11D0E0
    void Invalidate() { mValid = 0; }

    // Wii's names. The corners of the two triangles hit, and the corners they share: how many,
    // copied to `shared`.
    static void ExtractVertexData(RaycastLastHit a, RaycastLastHit b, EVec3 *aCorners,
                                  EVec3 *bCorners, ERLevel *level); // 0x3F8F38
    static int CoincidenceTest(RaycastLastHit a, RaycastLastHit b, EVec3 *shared,
                               ERLevel *level); // 0x3F9260
};

#endif
