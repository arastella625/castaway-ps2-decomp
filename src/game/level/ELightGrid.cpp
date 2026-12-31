#include "game/level/ELightGrid.h"
#include "game/level/LevelLightingTuning.h"
#include "game/simulator/core/Lot.h"

extern f32 sAmbientPortalScaler; // 0x492104  Wii's name
extern f32 k_maxPortalColor;     // 0x492100  Wii's name

static inline f32 ClampColor(f32 value)
{
    return value >= 0.0f ? value <? 2.0f : 0.0f;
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

// Keeps the `count` strongest lights of a range, strongest first: by reach over distance, squared,
// on the ground.
void ELightGrid::RoomData::FindClosestLights(const EVec3 &pos, int first, int end, const LightData *lights,
                                             LightWeight *weights, int count)
{
    for (int i = first; i < end; i++) {
        const LightData &light = lights[i];
        EVec3 offset;
        offset.x = pos.x - light.mPos.x;
        offset.y = pos.y - light.mPos.y;
        f32 distance = offset.x * offset.x + offset.y * offset.y;
        if (distance == 0.0f)
            distance = 0.0001f;
        f32 weight = light.mFalloff * light.mFalloff / distance;
        for (int j = 0; j < count; j++) {
            if (weight > weights[j].mWeight) {
                for (int k = count - 1; k > j; k--)
                    weights[k] = weights[k - 1];
                weights[j].mIndex = i;
                weights[j].mWeight = weight;
                break;
            }
        }
    }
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
    return GetLightsAtLocationInline(pos, room);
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

// Sorts the level's lights by room and kind, or only asks them again when none has changed.
void ELightGrid::Update(const TNodeList<EILight *> &lights, EInstance **, int, int numRooms)
{
    if (mOutdated || EILight::HaveLightsChanged()) {
        mOutdated = false;
        EILight::SetHaveLightsChanged(false);
        mNumUpdates++;
        mNumEvaluations = 0;
        if (lights.GetSize() == 0)
            return;
        if (numRooms == 0)
            return;
        mFirstPortal = mEndPortal = 0;
        mFirstPoint = mEndPoint = 256;
        mNumRooms = numRooms;
        for (int i = 0; i < numRooms; i++) {
            RoomData &room = mRooms[i];
            room.mFirstPortal = mEndPortal;
            room.mFirstPoint = mEndPoint;
            room.mNumDirectional = 0;
            for (NLIteratorPtrType *node = lights.Head(); node; node = node->mNext) {
                EILight *light = TNodeList<EILight *>::GetValue(node);
                s16 id, roomId, otherRoom;
                light->GetLocationId(id, roomId);
                if (roomId == i) {
                    int type = light->GetLightType();
                    if (type == 4) {
                        light->GetOtherSide(id, otherRoom);
                        if (roomId != otherRoom && otherRoom >= 0 && otherRoom < numRooms && mEndPortal < 256) {
                            LightData &data = mLights[mEndPortal++];
                            data.mLight = light;
                        }
                    } else if (type == 1) {
                        room.mAmbient.mLight = light;
                    } else if (type == 2) {
                        if (room.mNumDirectional >= 0 && room.mNumDirectional < 4) {
                            room.mDirectional[room.mNumDirectional].mLight = light;
                            room.mNumDirectional++;
                        }
                    } else if (type == 3) {
                        if (mEndPoint < 512) {
                            LightData &data = mLights[mEndPoint++];
                            data.mLight = light;
                        }
                    }
                }
            }
            room.mEndPortal = mEndPortal;
            room.mEndPoint = mEndPoint;
            EvaluatePointLights(room.mFirstPoint, room.mEndPoint);
            room.EvaluateAmbientAndDirectionalLights();
        }
        for (int i = 0; i < numRooms; i++) {
            RoomData &room = mRooms[i];
            f32 lumina = ConnectPortalLights(&room);
            if (i == 0) {
                room.mPortalLumina = 1.0f;
            } else {
                f32 perTile = lumina;
                perTile /= (f32)RoomManager::GetRoomManager()->GetRoom(i)->GetArea();
                if (perTile > 1.0f)
                    perTile = 1.0f;
                perTile *= g_levelLightingTuning.mPortalLuminaScale;
                room.mPortalLumina = perTile;
            }
            EvaluatePortalLights(room.mFirstPortal, room.mEndPortal);
        }
        AddLightsToVertices();
        EvaluateOuterLotLights();
    } else {
        EvaluateLights();
        if (mNumUpdates > 1) {
            if (mNumEvaluations >= 2)
                field_0x2abfc = true;
            else
                mNumEvaluations++;
        }
    }
}

// A door's or window's light: the other side's own light, and the lamps near it there.
void ELightGrid::EvaluatePortalLight(LightData *light, LightData **sources)
{
    EVec3 color(0.0f);
    EIPortalPointLight *portal = (EIPortalPointLight *)light->mLight;
    s16 id, otherRoom;
    portal->GetOtherSide(id, otherRoom);
    if (portal->GetRoomId() == 0 && otherRoom != 0)
        color += mRooms[otherRoom].mAmbient.mColor * sAmbientPortalScaler;
    if (otherRoom == 0) {
        int strongest = mRooms[otherRoom].GetStrongestDirectionalLightIndexInline();
        if (strongest >= 0)
            color += mRooms[otherRoom].mDirectional[strongest].mColor;
    }
    EVec3 pos(light->mPos);
    for (int i = 0; i < 8; i++) {
        LightData *source = sources[i];
        if (!source)
            break;
        EVec3 offset = source->mPos - pos;
        f32 distance = offset.MagSq();
        if (distance == 0.0f)
            distance = 0.0001f;
        f32 weight = source->mFalloff * source->mFalloff / distance;
        weight = weight <? 1.0f;
        color += weight * source->mColor;
    }
    f32 most = k_maxPortalColor;
    if (color.x > most)
        most = color.x;
    if (color.y > most)
        most = color.y;
    if (color.z > most)
        most = color.z;
    color *= k_maxPortalColor / most;
    portal->SetColor(color);
    EVec3 dir;
    portal->LightingParameters(dir, light->mFalloff, light->mPos, light->mColor);
}
