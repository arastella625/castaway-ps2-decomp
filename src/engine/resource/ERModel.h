#ifndef ENGINE_RESOURCE_ERMODEL_H
#define ENGINE_RESOURCE_ERMODEL_H

#pragma interface

#include "game/level/EResource.h"
#include "engine/manager/EModelManager.h"

// Wii: ERModel, a resource. PS2 vtable 0x505AA8; its type-info object 0x5B9548 is named "ERModel" by
// the static initializer (0x3DF330 is called with the name string). Fields not laid out yet.
class ERModel : public EResource {
public:
    u8 pad_0x14[0xc];    // 0x14
    int mWeldable;       // 0x20  Wii: IsWeldable
    u8 pad_0x24[0x124];  // 0x24  New allocates 0x148 bytes

    static ETypeInfo m_typeInfo; // 0x5B9548

    virtual void SafeDelete();
    virtual const ETypeInfo *GetTypeInfo() const;
    virtual const char *GetTypeName() const;
    virtual u32 GetTypeKey() const;
    virtual u16 GetTypeVersion() const;
    virtual ~ERModel();                          // 0x443070
    virtual void Refresh(EFile *file);           // 0x4539B0
    virtual void DelRefSubResources();           // 0x4539D0
    virtual void AddRefSubResources();           // 0x453A38
    virtual int TryIncrementSubResources();      // 0x453AA0

    // Wii's names; SimModelTSC6's functions of the same names call them with a region.
    void UnregisterUserSelectedMorphTargetInRegion(int region);  // 0x454260
    void PromoteCurrentBrowseMorphTarget(int region);            // 0x444EB0
    void CopyWeightsFromUserSelectedToCurrentBrowse(int region); // 0x4541B0
    // Wii's names, from SimModelPart's functions that call them.
    void WeldSharedVerts(ERModel *other, f32 distance); // 0x443AB0
    void RebuildAfterWelding();                         // 0x453EC0
    void CleanMorphTargets(bool a);                     // 0x4545D0
    void TransformModelUV(const struct EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e,
                          bool f);                      // 0x454AA0
    int GetNumLattices();                               // 0x454948
    void FreeAllMorphTargetAndLatticeResource(bool a);  // 0x4546D0
    void RegisterCurrentBrowseMorphTarget(u32 id, int index); // 0x453F78
    bool IsWeldable() const { return mWeldable; }       // inlined on PS2
    // The names are ours, from what they call on every sub-model's shaders:
    // ESubModelShader::FreeStripResource and FreeMorphStripResource.
    void FreeStripResources();  // 0x4547E0
    void FreeMorphStripResources(); // 0x454848
    void Draw(class ERC *erc); // 0x453E38  SAnimator2::DrawProps
    void LoadModel(EFile *file); // 0x4435F8  Wii: LoadFromFile when the file is not null

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x44FFF0
    void *operator new(unsigned int size, void *place); // 0x450020
    ERModel();                                          // 0x442E28
    static EStorable *New();                            // 0x44FEE8
    static void Construct(ERModel *object);             // 0x44FF10
    static void Destruct(ERModel *object);              // 0x44FF38
};

#endif
