#include "game/level/ELightGrid.h"

static inline f32 ClampColor(f32 value)
{
    return value >= 0.0f ? value <? 2.0f : 0.0f;
}

static inline int ClampTile(int value)
{
    return value < 0 ? 0 : value <= 62 ? value : 62;
}

void ELightGrid::LightData::Clear()
{
    mPos = EVec3(0.0f);
    mColor = EVec3(0.0f);
    mFalloff = 0.0f;
    mLight = 0;
}

void ELightGrid::RoomData::Flush()
{
    mAmbient.Clear();
    for (int i = 0; i < 4; i++)
        mDirectional[i].Clear();
    mNumDirectional = 0;
    mEndPortal = 0;
    mFirstPortal = 0;
    mEndPoint = 256;
    mFirstPoint = 256;
}

int ELightGrid::RoomData::GetStrongestDirectionalLightIndex() const
{
    f32 most = -10.0f;
    int strongest = -1;
    for (int i = 0; i < mNumDirectional; i++) {
        if (mDirectional[i].mLight && mDirectional[i].mLight->mIntensity > most) {
            most = mDirectional[i].mLight->mIntensity;
            strongest = i;
        }
    }
    return strongest;
}

void ELightGrid::RoomData::EvaluateAmbientAndDirectionalLights()
{
    if (mAmbient.mLight)
        mAmbient.mLight->LightingParameters(mAmbient.mPos, mAmbient.mFalloff, mAmbient.mPos, mAmbient.mColor);
    for (int i = 0; i < mNumDirectional; i++) {
        EVec3 pos;
        LightData &light = mDirectional[i];
        if (light.mLight)
            light.mLight->LightingParameters(light.mPos, light.mFalloff, pos, light.mColor);
    }
}

void ELightGrid::EvaluatePointLights(int first, int end)
{
    EVec3 dir;
    for (int i = first; i < end; i++) {
        LightData &light = mLights[i];
        light.mLight->LightingParameters(dir, light.mFalloff, light.mPos, light.mColor);
        light.mColor.x = ClampColor(light.mColor.x);
        light.mColor.y = ClampColor(light.mColor.y);
        light.mColor.z = ClampColor(light.mColor.z);
    }
}

void ELightGrid::EvaluateLights()
{
    EvaluatePointLights(mFirstPoint, mEndPoint);
    EvaluateAmbientAndDirectionalLights();
    EvaluatePortalLights(mFirstPortal, mEndPortal);
    EvaluateOuterLotLights();
}

// Room 0 is the outside.
void ELightGrid::EvaluateOuterLotLights()
{
    if (mNumRooms) {
        RoomData &room = mRooms[0];
        mOuterLotLights.mAmbient = room.mAmbient.mColor;
        mOuterLotLights.mNumDirectional = 0;
        for (int i = 0; i < room.mNumDirectional; i++) {
            mOuterLotLights.mDirectional[i].mColor = room.mDirectional[i].mColor;
            mOuterLotLights.mDirectional[i].mDirection = room.mDirectional[i].mPos;
            mOuterLotLights.mNumDirectional++;
        }
        mOuterLotLights.mNumPoints = 0;
    }
}

void ELightGrid::EvaluateAmbientAndDirectionalLights()
{
    for (int i = 0; i < mNumRooms; i++)
        mRooms[i].EvaluateAmbientAndDirectionalLights();
}

void ELightGrid::EvaluatePortalLights(int first, int end)
{
    for (int i = first; i < end; i++)
        EvaluatePortalLight(&mLights[i], mPortalSources[i]);
}

const s16 *ELightGrid::GetLightsAtLocation(const EVec3 &pos, int room) const
{
    int x = (int)(pos.x + 0.5f);
    int y = (int)(pos.y + 0.5f);
    x = ClampTile(x);
    y = ClampTile(y);
    const VertexData &vertex = mVertices[x][y];
    for (int i = 0; i < 4; i++) {
        if (vertex.mRooms[i] == room)
            return vertex.mLights[i];
    }
    return m_lightVertexDummy;
}

// Finds the lights behind each of the room's portal lights, and adds up what comes in from outside.
f32 ELightGrid::ConnectPortalLights(RoomData *room)
{
    f32 lumina = 0.0f;
    for (int i = room->mFirstPortal; i < room->mEndPortal; i++) {
        EIPortalPointLight *light = (EIPortalPointLight *)mLights[i].mLight;
        LightData **sources = mPortalSources[i];
        EVec3 pos;
        light->GetPosition(pos);
        LightWeight weights[8];
        s16 id, otherRoom, thisRoom;
        light->GetOtherSide(id, otherRoom);
        if (otherRoom == 0) {
            light->GetLocationId(id, thisRoom);
            if (thisRoom != otherRoom)
                lumina += light->GetLumina();
        }
        mRooms[otherRoom].FindClosestPointLights(pos, mLights, weights, 8);
        for (int j = 0; j < 8; j++) {
            if (weights[j].mIndex != -1)
                sources[j] = &mLights[weights[j].mIndex];
            else
                sources[j] = 0;
        }
    }
    return lumina;
}

#ifdef NON_MATCHING
// 0x1816A8: 153 of 170 words differ in place, 75 match when aligned. The logic is complete. The
// game keeps only -1 and the room data's size out of the loops; here the loop over rooms also has
// its other constants and addresses moved out. Tried: the test in the for, the vertex and the room
// data as references or spelled out each time, a reference to the best weight, an s8 room.
// Each corner gets, for each of its rooms, the four strongest of the closest point lights and
// portal lights; at least two places are for portal lights.
void ELightGrid::AddLightsToVertices()
{
    EVec3 pos;
    pos.z = 0.0f;
    for (int x = 2; x < 62; x++) {
        for (int y = 2; y < 62; y++) {
            VertexData &vertex = mVertices[x][y];
            pos.x = (f32)x;
            pos.y = (f32)y;
            for (int i = 0; i < 4; i++) {
                int id = vertex.mRooms[i];
                if (id == -1)
                    break;
                LightWeight weights[4];
                GetRoomData(id).FindClosestPointLights(pos, mLights, weights, 4);
                int count = 0;
                while (count < 4 && weights[count].mIndex != -1)
                    count++;
                if (count > 2)
                    count = 2;
                GetRoomData(id).FindClosestPortalLights(pos, mLights, weights + count, 4 - count);
                for (int j = 0; j < 4; j++) {
                    int best = 0;
                    f32 most = -2.0f;
                    for (int k = 0; k < 4; k++) {
                        if (weights[k].mWeight > most) {
                            most = weights[k].mWeight;
                            best = k;
                        }
                    }
                    weights[best].mWeight = -2.0f;
                    vertex.mLights[i][j] = weights[best].mIndex;
                }
            }
        }
    }
}
#endif

// Wii: a function.
static inline void MergeLightWeights(int room, const ELightGrid::VertexData *vertex, f32 weight,
                                     ELightGrid::LightWeight *weights, int &count)
{
    for (int i = 0; i < 4; i++) {
        if (vertex->mRooms[i] == room) {
            const s16 *lights = vertex->mLights[i];
            for (int j = 0; j < 4; j++) {
                int index = lights[j];
                if (index == -1)
                    break;
                int k;
                for (k = 0; k < count; k++) {
                    if (weights[k].mIndex == index) {
                        weights[k].mWeight += weight;
                        break;
                    }
                }
                if (k == count) {
                    int added = count++;
                    weights[added].mIndex = index;
                    weights[added].mWeight = weight;
                }
            }
            break;
        }
    }
}

// The lights at a place: its tile's three nearest corners, each by its share.
void ELightGrid::GetLightWeightsAtLocation(const EVec3 &pos, int room, LightWeight *weights)
{
    int x = (int)pos.x;
    int y = (int)pos.y;
    f32 u = pos.x - (f32)x;
    f32 v = pos.y - (f32)y;
    if (x < 0 || x > 62 || y < 0 || y > 62)
        return;
    f32 rest = 1.0f - u;
    f32 w = rest - v;
    const VertexData *vertex;
    if (w > 0.0f) {
        vertex = &mVertices[x][y];
    } else {
        vertex = &mVertices[x + 1][y + 1];
        w = -w;
        u = 1.0f - v;
        v = rest;
    }
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (vertex->mRooms[i] == room) {
            const s16 *lights = vertex->mLights[i];
            for (int j = 0; j < 4; j++) {
                int index = lights[j];
                if (index == -1)
                    break;
                int added = count++;
                weights[added].mIndex = index;
                weights[added].mWeight = w;
            }
            break;
        }
    }
    vertex = &mVertices[x + 1][y];
    MergeLightWeights(room, vertex, u, weights, count);
    vertex = &mVertices[x][y + 1];
    MergeLightWeights(room, vertex, v, weights, count);
}
