#ifndef GAME_ISIMINSTANCE_H
#define GAME_ISIMINSTANCE_H

#pragma interface

#include "common/types.h"
#include "engine/graphics/ELights.h"
#include "engine/graphics/RaycastLastHit.h"
#include "game/animation/SAnimator2.h"
#include "game/level/EIStaticModel.h"
#include "game/simulator/core2/TreeSim.h"

class ERLevel;
class cXObject;

// Wii: ISimInstance, the model of a simulator object on the lot. PS2 vtable 0x4DB5C8, with
// EIStaticModel's own second table (0x4B3028) and a third at 0x4DB590 for the IBaseSimInstance
// base at 0x380.
class ISimInstance : public EIStaticModel, public IBaseSimInstance {
public:
    static ETypeInfo m_typeInfo; // 0x5B8FD0

    virtual void SafeDelete();                             // 0x343470
    virtual const ETypeInfo *GetTypeInfo() const;          // 0x3434A8
    virtual const char *GetTypeName() const;               // 0x3434B8
    virtual u32 GetTypeKey() const;                        // 0x3434C8
    virtual u16 GetTypeVersion() const;                    // 0x3434D8
    virtual ~ISimInstance();                               // 0x338358
    virtual bool HasInteractions();                        // 0x338498
    // The Wii's names, from its table of the same length. SetObjOrient, SetCursFlags, GetCursFlags
    // and GetSimInstance override IBaseSimInstance's, so their slots are in the third table.
    virtual void Create(cXObject *object, class EHouse *house); // 0x343570  +0x160
    virtual void OrientSubObject(cXObject *object);        // 0x343578
    virtual void SetObjOrient();                           // 0x343580
    virtual void SetCarryOrient();                         // 0x343588
    virtual void CreateShadow();                           // 0x343590
    virtual void InsertSubModelsInHouse(ERLevel *level);   // 0x343598
    virtual void RemoveSubModelsFromHouse(ERLevel *level); // 0x3435A0  +0x188
    virtual void PropigateFlagsToSubModels();              // 0x3435A8
    virtual ISimInstance *GetShadow();                     // 0x3435B0
    virtual void CleanupStuff(ERLevel *level);             // 0x3435B8  +0x1a0
    virtual void SetOutOfWorld();                          // 0x3435C0
    virtual void StartBurp();                              // 0x3435C8
    virtual int GetTreeType();                             // 0x3435D0
    virtual EVec3 GetObCenter();                           // 0x3435D8
    virtual void SetCursFlags(u32 flags);                  // 0x343600
    virtual u32 GetCursFlags();                            // 0x343608
    virtual ISimInstance *GetSimInstance();                // 0x343610
    virtual void SetPlacementError(bool error);            // 0x34D478
    virtual bool IsMultiTilePart();                        // 0x343618

    cXObject *mObject;       // 0x390  Wii: GetXOb
    u32 mFlags;              // 0x394  Wii +0x370, GetCursFlags: the highlight bits among others
    u8 pad_0x398[0x4];
    EAnimController mAnimController; // 0x39c  Wii +0x378
    int mInteractionsFrame;  // 0x44c  HasInteractions asks again after it. Name ours
    bool mHasInteractions;   // 0x450  its last answer (Wii: a byte). Name ours
    class EILight *mLights[2]; // 0x454  Wii +0x42C: the destructor takes both out of the level. Name ours
    RaycastLastHit mGroundHit;   // 0x45c  where the ground was last found: under the model, under it
    RaycastLastHit mTerrainHit;  // 0x48c  once more, and for its shadow. Names ours
    RaycastLastHit mShadowHit;   // 0x4bc

    static EVec3 _ERRORLight;    // 0x5252D0  Wii's names: the light on an object that can't be placed
    static ELights _ERRORLightCur; // 0x5251D8

    ISimInstance(); // 0x338260
    void *operator new(unsigned int size);              // 0x343508
    void *operator new(unsigned int size, void *where); // 0x343568

    // The type-info object's callbacks (Wii names).
    static EStorable *New();                     // 0x343400
    static void Construct(ISimInstance *object); // 0x343428
    static void Destruct(ISimInstance *object);  // 0x343450

    void SetHighlight(u32 mask, bool on); // 0x34D498  Wii's name: sets or clears bits of mFlags
    EVec3 GetLastNodePos(); // 0x338580  Wii's name
    int GetIsPerson(); // 0x34D4C0, Wii's name
    class ObjSelector *GetSelector(); // 0x34D4F0  Wii's name
};
STATIC_ASSERT(ISimInstance_size, sizeof(ISimInstance) == 0x4f0);

#endif
