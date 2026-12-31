#ifndef GAME_EIFLOOR_H
#define GAME_EIFLOOR_H

#pragma interface

#include "engine/graphics/EInstance.h"

class EDL;
class EResource;

// Wii: EFloorTileGroup, the floor tiles that share a shader. Only what its destructor and
// EIFloor::DrawShadow read; the field names are ours.
class EFloorTileGroup {
public:
    EFloorTileGroup *mNext; // 0x00
    EDL *mDL;               // 0x04
    u32 pad_0x8[2];
    EResource *mShader;     // 0x10

    ~EFloorTileGroup(); // 0x34BEF0
};

// Wii: EIFloor, the floor's render instance (game/unity on Wii). PS2 vtables 0x4DA398 and
// 0x4DA350. The field names are ours; what follows the bounds is not laid out.
class EIFloor : public EInstance {
public:
    u32 pad_0x80;
    u16 mNumRooms;             // 0x84  Wii +0x7C: GetNumRoomID
    u8 pad_0x86[0x82];
    EFloorTileGroup *mGroups;  // 0x108  Wii +0x100: Cleanup deletes the list
    int field_0x10c;           // 0x10c  Wii +0x104
    int field_0x110;           // 0x110  Wii +0x108
    EBound3 mFloorBounds;      // 0x114  VisibilityTest
    // ERLevel::Draw sets both each frame. Names ours.
    f32 mOcclusionHeight;      // 0x12c  what is lower can't be seen through the door from outside
    bool mOutOfSight;          // 0x130
    u32 pad_0x134;
    int field_0x138;           // 0x138

    static ETypeInfo m_typeInfo; // 0x5B9070

    void operator delete(void *block); // 0x34BC78
    static int m_nAlloced; // 0x49AD8C  Wii's name: how many are in use

    virtual void SafeDelete();                       // 0x347530
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x347568
    virtual const char *GetTypeName() const;         // 0x347578
    virtual u32 GetTypeKey() const;                  // 0x347588
    virtual u16 GetTypeVersion() const;              // 0x347598
    virtual ~EIFloor();                              // 0x3475C8
    virtual void Update();                           // 0x347630
    virtual void DoLightingCalculation();            // 0x32E030
    virtual int VisibilityTest(E3DWindow &window);   // 0x34BC08
    virtual void Draw(ELevelDrawData &data);         // 0x32E4B8
    virtual void DrawShadow(ELevelDrawData &data);   // 0x34BBB0
    virtual const char *GetInstName(InstType &type); // 0x34BED0
    virtual int GetNumRoomID();                      // 0x347638

    void Cleanup();                    // 0x34BE10
    void DrawStencil(ELevelDrawData &data, int value); // 0x34BAB8  Wii's name
    static class ERShader *m_sCeilingShader; // 0x49AD90  Wii's name
    static void LoadCeilingShader();   // 0x34BD80
    static void UnloadCeilingShader(); // 0x34BDD0
    static void DestroyFloors();       // 0x32E858
    static void CreateFloors(class EHouse *house); // 0x34BCC8  Wii's name
    static bool m_bRebuildFloors;      // 0x49ADA4  Wii's name
    // Wii's name. Whether the changed floors can be built; FloorPainter::PaintFloor undoes
    // them when not.
    static bool TestCreateFloors();    // 0x34BEB0
};

#endif
