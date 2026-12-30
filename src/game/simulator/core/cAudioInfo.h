#ifndef GAME_SIMULATOR_CORE_CAUDIOINFO_H
#define GAME_SIMULATOR_CORE_CAUDIOINFO_H

#include "game/simulator/core/cXObject.h"
#include "game/simulator/core/ObjectModule.h"

// Wii: cAudioWorldCoord, a sound's position in world units. Field names ours.
struct cAudioWorldCoord {
    f32 mX;     // 0x00
    f32 mY;     // 0x04
    f32 mZ;     // 0x08
    int mValid; // 0x0c
};

// Wii: cAudioInfo, the sound code's questions about the world. Only two are known.
class cAudioInfo {
public:
    static int GetObjectData(int id, int param); // 0x1E81F0
    // Wii: GetObjectPosition, inlined on PS2 (cBoxX::GetInstanceSurroundVol). An object's tile
    // position (four bits of fraction) and elevation in world units; the axes swap.
    static int GetObjectPosition(int id, cAudioWorldCoord &coord)
    {
        cXObject *object = GetObjectModule()->GetObjectFromID(id);
        if (!object)
            return 0;
        FTilePt location = object->GetLocationRef();
        coord.mX = location.mY * 0.0625f;
        coord.mY = location.mX * 0.0625f;
        coord.mZ = object->field_0xcc * 0.0625f;
        coord.mValid = 1;
        return 1;
    }
};

#endif
