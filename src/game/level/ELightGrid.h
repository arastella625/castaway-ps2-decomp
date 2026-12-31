#ifndef GAME_LEVEL_ELIGHTGRID_H
#define GAME_LEVEL_ELIGHTGRID_H

#include "base/core/EContainerStream.h"
#include "common/EVec3.h"
#include "engine/graphics/ELights.h"
#include "game/level/EIPointLight.h"

static inline int ClampTile(int value)
{
    return value < 0 ? 0 : value <= 62 ? value : 62;
}

// Wii: ELightGrid, ERLevel's +0x18: which lights reach which corner of the lot's tiles. The names
// of its functions and nested classes are the Wii's, and so are the offsets; the fields' are ours.
class ELightGrid {
public:
    // A light and what its LightingParameters answered.
    struct LightData {
        EVec3 mPos;     // 0x00  a directional light keeps its direction here
        f32 mFalloff;   // 0x0c
        EVec3 mColor;   // 0x10
        EILight *mLight; // 0x1c

        void Clear(); // 0x195540
    };

    // A light's index in mLights, and its weight at some place.
    struct LightWeight {
        s16 mIndex;  // 0x00  -1 for none
        f32 mWeight; // 0x04

        LightWeight() : mIndex(-1), mWeight(-1.0f) {}
    };

    struct RoomData {
        LightData mAmbient;        // 0x00
        LightData mDirectional[4]; // 0x20
        int mNumDirectional;       // 0xa0
        f32 mPortalLumina;         // 0xa4  ConnectPortalLights' answer over the room's area
        int mFirstPortal;          // 0xa8  a range of mLights
        int mEndPortal;            // 0xac
        int mFirstPoint;           // 0xb0  the same
        int mEndPoint;             // 0xb4

        void Flush(); // 0x194ED0
        void FindClosestLights(const EVec3 &pos, int first, int end, const LightData *lights,
                               LightWeight *weights, int count); // 0x194F48
        int GetStrongestDirectionalLightIndex() const;           // 0x195048
        void EvaluateAmbientAndDirectionalLights();              // 0x195330
        // The same, for EvaluatePortalLight, which contains it.
        int GetStrongestDirectionalLightIndexInline() const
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
        // Wii: functions; inlined on PS2.
        void FindClosestPointLights(const EVec3 &pos, const LightData *lights, LightWeight *weights, int count)
        {
            FindClosestLights(pos, mFirstPoint, mEndPoint, lights, weights, count);
        }
        void FindClosestPortalLights(const EVec3 &pos, const LightData *lights, LightWeight *weights, int count)
        {
            FindClosestLights(pos, mFirstPortal, mEndPortal, lights, weights, count);
        }
    };

    // A tile corner: up to four rooms meet there, each with its four lights.
    struct VertexData {
        s8 mRooms[4];      // 0x00
        s16 mLights[4][4]; // 0x04  indexes in ELightGrid::mLights
    };

    int mNumUpdates;                // 0x00  Update counts the times it rebuilds
    int mNumEvaluations;            // 0x04
    int mFirstPortal;               // 0x08
    int mEndPortal;                 // 0x0c
    int mFirstPoint;                // 0x10
    int mEndPoint;                  // 0x14
    LightData mLights[512];         // 0x18  portal lights, and point lights from 256
    LightData *mPortalSources[256][8]; // 0x4018  the lights behind each portal light
    int mNumRooms;                  // 0x6018
    RoomData mRooms[40];            // 0x601c
    VertexData mVertices[63][63];   // 0x7cdc  by x and y
    ELights mOuterLotLights;        // 0x2ab00
    bool mOutdated;                 // 0x2abf8  Wii: SetOutdated
    bool field_0x2abfc;             // 0x2abfc  Update sets it after three quiet evaluations

    static s16 m_lightVertexDummy[4]; // 0x50C0B0

    // Wii: functions; inlined on PS2.
    RoomData &GetRoomData(int room) { return mRooms[room]; }
    void SetOutdated(bool outdated) { mOutdated = outdated; }

    void Flush();                                                           // 0x180FD8
    // The second and third parameters aren't read.
    void Update(const TNodeList<EILight *> &lights, EInstance **, int, int numRooms); // 0x1810D0
    f32 ConnectPortalLights(RoomData *room);                                // 0x181480
    void AddLightsToVertices();                                             // 0x1816A8
    void EvaluatePortalLight(LightData *light, LightData **sources);        // 0x181950
    void GetLightWeightsAtLocation(const EVec3 &pos, int room, LightWeight *weights); // 0x181CE8
    void EvaluatePointLights(int first, int end);                           // 0x1950A8
    void EvaluateLights();                                                  // 0x1951B8
    void EvaluateOuterLotLights();                                          // 0x195208
    void EvaluateAmbientAndDirectionalLights();                             // 0x1952D0
    void EvaluatePortalLights(int first, int end);                          // 0x195400
    const s16 *GetLightsAtLocation(const EVec3 &pos, int room) const;       // 0x195480
    // The same, for ERLevel::GetLightsAtLocation, which contains it.
    const s16 *GetLightsAtLocationInline(const EVec3 &pos, int room) const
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
};
STATIC_ASSERT(ELightGrid_RoomData_size, sizeof(ELightGrid::RoomData) == 0xb8);
STATIC_ASSERT(ELightGrid_size, sizeof(ELightGrid) == 0x2ac00);

#endif
