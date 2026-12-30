#ifndef ENGINE_RESOURCE_ERMODEL_H
#define ENGINE_RESOURCE_ERMODEL_H

#pragma interface

#include "common/EBound3.h"
#include "game/level/EResource.h"
#include "base/core/ENDummy.h"
#include "base/core/MdfData.h"
#include "base/core/SimsLightInfo.h"
#include "common/EBound3.h"
#include "common/EBoundSphere.h"
#include "engine/graphics/ESubModel.h"
#include "engine/manager/EModelManager.h"

class ENLattice;

// Wii: ERModel, a resource. PS2 vtable 0x505AA8; its type-info object 0x5B9548 is named "ERModel" by
// the static initializer (0x3DF330 is called with the name string). The field names are ours.
class ERModel : public EResource {
public:
    MdfData mMdf;                // 0x14
    TArray<ESubModel, TArrayERModelAllocator> mSubModels;     // 0x4C
    EBoundSphere mBoundSphere;   // 0x58
    EBound3 mBound;              // 0x68
    EBound3 field_0x80;          // 0x80
    f32 mScale;                  // 0x98
    u32 field_0x9c;              // 0x9C
    TArray<SimsLightInfo, TArrayERModelAllocator> mLights;    // 0xA0
    ERModel **mBrowseTargets;    // 0xAC  Wii: the current browse morph targets
    f32 *mBrowseWeights;         // 0xB0
    u8 mNumBrowseTargets;        // 0xB4
    ERModel **mUserTargets;      // 0xB8  Wii: the user-selected morph targets, two to a region
    f32 *mUserWeights;           // 0xBC
    u8 mNumUserTargets;          // 0xC0
    u32 field_0xc4;              // 0xC4
    TArray<BSplineVolume, TArrayERModelAllocator> mLattices;  // 0xC8
    TArray<ENLattice, TArrayERModelAllocator> mSceneLattices; // 0xD4
    TArray<ENDummy, TArrayERModelAllocator> mDummies;         // 0xE0
    TArray<ENCamera, TArrayERModelAllocator> mCameras;        // 0xEC
    u8 field_0xf8;               // 0xF8
    s8 field_0xf9;               // 0xF9
    u32 field_0xfc;              // 0xFC
    void *field_0x100;           // 0x100
    u32 field_0x104;             // 0x104
    EVec3 field_0x108[4];        // 0x108
    EMat4 *mScaleMatrix;         // 0x138
    u8 field_0x13c;              // 0x13C
    bool mUVTransformed;         // 0x140
    bool mMorphDirty;            // 0x144  New allocates 0x148 bytes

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

    // Wii's names, from SimModelPart's functions that call them.
    void WeldSharedVerts(ERModel *other, f32 distance); // 0x443AB0
    bool IsWeldable() const { return mMdf.field_0xc; }  // inlined on PS2; Wii: IsWeldable reads +0x20
    void AllocateMorphTargetArray(u32 browseCount, u32 regionCount); // 0x444940
    void LoadModel(EFile *file); // 0x4435F8  Wii: LoadFromFile when the file is not null
    void LoadFromFile(EFile *file); // 0x4431B8  Wii name
    void FinishLoad(char flags); // 0x443620  Wii name
    int GetShaderCount();        // 0x453B50
    EMat4 *GetScaleMatrix();     // 0x453B88
    void DeallocateScaleMatrix();                                         // 0x453C10
    void CalcOrientedBoundSphere(const EMat4 &matrix, EBoundSphere &out); // 0x453C50
    void DrawGeometry(ERC *erc); // 0x453D48
    void DrawHierarchical(ERC *erc, EMat4 *matrices, struct EACNodeState *states, int count); // 0x4437E0
    void DrawAsShadow(ERC *erc); // 0x453DC0
    void Draw(ERC *erc);         // 0x453E38
    void RebuildAfterWelding();  // 0x453EC0
    bool RegisterCurrentBrowseMorphTarget(ERModel *target, int index); // 0x444B50
    ERModel *RegisterCurrentBrowseMorphTarget(u32 id, int index);      // 0x453F78
    void UnregisterAllMorphTargets();                         // 0x454030
    void UnregisterCurrentBrowseMorphTargets();               // 0x4540B8
    void UnregisterCurrentBrowseMorphTarget(int index);       // 0x444C80
    void UnregisterCurrentBrowseMorphTarget(ERModel *target); // 0x454130
    void CopyWeightsFromUserSelectedToCurrentBrowse(int region); // 0x4541B0
    void UnregisterUserSelectedMorphTargetInRegion(int region);  // 0x454260
    void UnregisterUserSelectedMorphTarget(int index);           // 0x444D98
    void PromoteCurrentBrowseMorphTarget(int region);            // 0x444EB0
    bool SetCurrentBrowseMorphTargetWeight(int index, f32 weight, f32 scale); // 0x4542B8
    void ClearCurrentBrowseMorphTargetWeights();  // 0x454338
    void ResetStripsMorph();                      // 0x454380
    int ApplyMorphTargetsToStripsMorph();         // 0x4543F0
    void ApplyLatticesToStripsMorph();            // 0x4544A0
    void BuildDisplayListStripsMorph();           // 0x454558
    void CleanMorphTargets(bool keepStrips);      // 0x4545D0
    void FreeAllMorphTargetAndLatticeResource(bool keepStrips);   // 0x4546D0
    void FreeStripResource();                     // 0x4547E0  our name
    void FreeMorphStripResource();                // 0x454848  our name
    void SetLatticeWeight(int lattice, int keyframe, f32 weight); // 0x4548B0
    int GetNumLatticeKeyframes(int lattice);      // 0x454908
    int GetNumLattices();                         // 0x454948
    void CreateLatticeParameterVerts();           // 0x454950
    void FreeLatticeResource();                   // 0x4549C0
    bool HasModifiableColor();                    // 0x454A28
    void TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e,
                          bool f);                // 0x454AA0

    // Our names; inlined on PS2.
    void FreeMorphTargetArrays()
    {
        MainHeap()->Free(mUserTargets);
        mUserTargets = 0;
        MainHeap()->Free(mUserWeights);
        mUserWeights = 0;
        mNumUserTargets = 0;
        MainHeap()->Free(mBrowseTargets);
        mBrowseTargets = 0;
        MainHeap()->Free(mBrowseWeights);
        mBrowseWeights = 0;
        mNumBrowseTargets = 0;
    }
    void CleanMorphTargetsInline(bool keepStrips)
    {
        for (int i = 0; i < mNumBrowseTargets; i++)
            UnregisterCurrentBrowseMorphTarget(i);
        for (int j = 0; j < mNumUserTargets; j++)
            UnregisterUserSelectedMorphTarget(j);
        if (!keepStrips)
            mMorphDirty = true;
        FreeMorphTargetArrays();
    }

    // New, Construct and Destruct are the type-info object's callbacks (Wii names): a new
    // object, one built in place, and one destroyed in place.
    void *operator new(unsigned int size);              // 0x44FFF0
    void *operator new(unsigned int size, void *place); // 0x450020
    void operator delete(void *block) { _modelman.Free(block); }
    ERModel();                                          // 0x442E28
    static EStorable *New();                            // 0x44FEE8
    static void Construct(ERModel *object);             // 0x44FF10
    static void Destruct(ERModel *object);              // 0x44FF38
};

#endif
