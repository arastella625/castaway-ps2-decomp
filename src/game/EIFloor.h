#ifndef GAME_EIFLOOR_H
#define GAME_EIFLOOR_H

#pragma interface

#include "engine/graphics/EInstance.h"

// Wii: EIFloor, the floor's render instance (game/unity on Wii). PS2 vtables 0x4DA398 and
// 0x4DA350. Its own fields are not laid out yet.
class EIFloor : public EInstance {
public:
    static ETypeInfo m_typeInfo;

    void operator delete(void *block); // 0x34BC78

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
    static void UnloadCeilingShader(); // 0x34BDD0
    static void DestroyFloors();       // 0x32E858
    // Wii's name. Whether the changed floors can be built; FloorPainter::PaintFloor undoes
    // them when not.
    static bool TestCreateFloors();    // 0x34BEB0
};

#endif
