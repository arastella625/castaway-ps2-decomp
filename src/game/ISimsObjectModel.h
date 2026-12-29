#ifndef GAME_ISIMSOBJECTMODEL_H
#define GAME_ISIMSOBJECTMODEL_H

#pragma interface

#include "common/types.h"
#include "base/core/EContainerStream.h"
#include "game/ISimInstance.h"
#include "game/animation/SAnimator2.h"

class EIWallPart;
class cXObject;

// Wii: ISimsObjectModel (game/unity), the model of a simulator object on the lot. PS2 vtables
// 0x4DAE50, 0x4DADD0 and 0x4DAE18 (the constructor at 0x330070 stores all three). PS2 offsets are
// the Wii's plus 0x24 from 0x390 to 0x4F0, then 0x2C.
class ISimsObjectModel : public ISimInstance {
public:
    class EHouse *mHouse;            // 0x4f0  Wii +0x4C4: Create. Name ours
    u8 pad_0x4f4[0x78];
    ISimInstance *mShadow;           // 0x56c  Wii +0x540: GetShadow
    TNodeList<ISimInstance *> mSubModels; // 0x570  Wii +0x544: InsertSubModelsInHouse. Name ours
    EIWallPart *mWall;               // 0x57c  Wii +0x550: a portal's wall, found by
                                     //        SetWallForPortal. Name ours
    u8 pad_0x580[0x70];

    ISimsObjectModel(); // 0x330070
    static void *operator new(unsigned int size)
    {
        void *model = MainHeap()->MallocAlignedWrapper(size, 16, 0, 0);
        memset(model, 0, size);
        return model;
    }

    static ETypeInfo m_typeInfo; // 0x5B8CA8

    virtual void SafeDelete();                       // 0x346A58
    virtual const ETypeInfo *GetTypeInfo() const;    // 0x346A90
    virtual const char *GetTypeName() const;         // 0x346AA0
    virtual u32 GetTypeKey() const;                  // 0x346AB0
    virtual u16 GetTypeVersion() const;              // 0x346AC0
    virtual ~ISimsObjectModel();                     // 0x330240
    virtual void Update();                           // 0x330998
    virtual void DoAnimation();                      // 0x3337D8
    virtual void DoLightingCalculation();            // 0x332F80
    virtual int VisibilityTest(E3DWindow &window);   // 0x333640
    virtual void Draw(ELevelDrawData &data);         // 0x333970
    virtual void DrawAsShadow(ELevelDrawData &data); // 0x333FD8
    virtual void Create(cXObject *object, class EHouse *house); // 0x34C978
    virtual void CreateShadow();                     // 0x34C7E0
    virtual void InsertSubModelsInHouse(ERLevel *level);   // 0x34C340
    virtual void RemoveSubModelsFromHouse(ERLevel *level); // 0x34C4D8
    virtual void PropigateFlagsToSubModels();        // 0x34C390
    virtual ISimInstance *GetShadow();               // 0x346B58
    virtual void CleanupStuff(ERLevel *level);       // 0x330550
    virtual void SetOutOfWorld();                    // 0x34C8B8
    virtual void StartBurp();                        // 0x34C8C0
    virtual int GetTreeType();                       // 0x34CA38
    virtual bool IsMultiTilePart();                  // 0x34D028
    virtual void OrentSubObject();                   // 0x334B80

    // Wii's names.
    s16 GetAdjacentRoom(bool refresh); // 0x34C740
    void UpdateAnimController();       // 0x34C8C8
    void SetWallForPortal();           // 0x332560
    void UpdateAnim(const struct ObjAnimDef *def); // 0x34C4B8
};

#endif
