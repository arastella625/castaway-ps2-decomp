#include "game/level/ELightGrid.h"

// Wii's name: the ambient colour of a room, and its strongest directional light by how far it
// shines down.
void EvaluateFloorLights(const ELightGrid &grid, int room, EVec3 &ambient, EVec3 &directional)
{
    const ELightGrid::RoomData *data = &grid.mRooms[room];
    if (data->mAmbient.mLight)
        ambient = data->mAmbient.mColor;
    else
        ambient = EVec3(0.0f);
    // BUG: the directional light is always the first room's; the Wii takes it from the same room.
    data = grid.mRooms;
    int light = data->GetStrongestDirectionalLightIndex();
    directional = light >= 0
        ? (-data->mDirectional[light].mPos.z >? 0.0f) * data->mDirectional[light].mColor
        : EVec3(0.0f);
}
