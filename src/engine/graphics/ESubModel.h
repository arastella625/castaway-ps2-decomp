#ifndef ENGINE_GRAPHICS_ESUBMODEL_H
#define ENGINE_GRAPHICS_ESUBMODEL_H

#include "base/core/ERedBlackTree.h"
#include "engine/graphics/BSplineVolume.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ResourceTArray.h"

class EDL;
class ERC;
struct EVec2;
struct ESMBuildDisplayListData;

// Wii: ESMSStrip, one triangle strip. The field names are ours.
struct ESMSStrip {
    s16 *mPositions;     // 0x00  four to a vertex
    void *field_0x4;     // 0x04
    void *field_0x8;     // 0x08
    void *field_0xc;     // 0x0C
    void *field_0x10;    // 0x10
    void *field_0x14;    // 0x14
    u32 field_0x18;      // 0x18
    void *field_0x1c[4]; // 0x1C
    u32 mVertexCount;    // 0x2C
    u8 pad_0x30[0x20];
};

// ESubModelShader.cpp has these; declared here so the first use does not instantiate them.
template <> TArray<ESMSStrip, TArrayERModelAllocator>::TArray();
template <> TArray<ESMSStrip, TArrayERModelAllocator>::~TArray();
template <> void TArray<ESMSStrip, TArrayERModelAllocator>::FreeAll();

// How one lattice bends a submodel: our name.
struct ESMLattice {
    u32 field_0x0;
    u32 field_0x4;
    void *mParameterVerts; // 0x8
};

// Wii: ESubModelShader, the strips of a model that share a shader. The field names are ours.
class ESubModelShader {
public:
    EDL *mDL;          // 0x00
    u32 field_0x4;     // 0x04
    ERShader *mShader; // 0x08
    u32 mShaderId;     // 0x0C
    u32 mFlags;        // 0x10
    TArray<ESMSStrip, TArrayERModelAllocator> mStrips;      // 0x14
    u32 field_0x20;    // 0x20
    f32 mMipMapBias;   // 0x24
    u32 field_0x28;    // 0x28
    TArray<ESMSStrip, TArrayERModelAllocator> mStripsMorph; // 0x2C
    ESubModelShader **mUserTargets;   // 0x38  Wii: the user-selected morph targets, two to a region
    u8 mNumUserTargets;               // 0x3C
    ESubModelShader **mBrowseTargets; // 0x40  Wii: the current browse morph targets
    u8 mNumBrowseTargets;             // 0x44
    ESMLattice *mLattices;            // 0x48
    int mNumLattices;                 // 0x4C
    u8 pad_0x50[0x1c];
    int field_0x6c;                   // 0x6C  CreateQuadTrees does nothing when the first one's is negative
    u8 pad_0x70[0x10];
    int mIndex;                       // 0x80

    ~ESubModelShader() { Deallocate(); }

    void DelRefSubResources();      // 0x40AB60
    void AddRefSubResources();      // 0x40AB98
    int TryIncrementSubResources(); // 0x40ABD8
    void Deallocate();              // 0x40AC18
    void DeallocateDisplayList(bool flush);             // 0x40AC78
    void DeallocateStripData(ESMSStrip *strip, bool a); // 0x3F95B8
    void FreeStripResource(bool a); // 0x40AD18
    void FreeMorphStripResource();  // 0x40ADB0
    void FreeLatticeResource();     // 0x40AEA0
    void DrawWireFrame(ERC *erc);   // 0x40AF70
    void AllocateStripsMorph();     // 0x3FAFB0
    void AllocateMorphTargetArray(u32 browseCount, u32 regionCount);           // 0x40AF78
    bool RegisterCurrentBrowseMorphTarget(ESubModelShader *target, int index); // 0x40B0A0
    void UnregisterCurrentBrowseMorphTarget(int index);                        // 0x40B158
    void UnregisterUserSelectedMorphTarget(int index);                         // 0x40B170
    void PromoteCurrentBrowseMorphTarget(int *indices, int region);            // 0x40B198
    void ResetStripsMorph();            // 0x40B208
    void BuildDisplayListStripsMorph(); // 0x3FB090
    int ApplyMorphTargetsToStripsMorph(f32 *browseWeights, f32 *userWeights);  // 0x3FB608
    void ApplyLatticesToStripsMorph();  // 0x3FC3C8
    void CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator> *lattices); // 0x3FC040
    void BuildDisplayList(ESMBuildDisplayListData *data);                      // 0x3FC7B0
    void BuildDisplayList(bool a, const char *name, bool b, f32 c, f32 d);     // 0x3FCDD8
    void GetMinMaxX(f32 *min, f32 *max); // 0x40B2A8
    bool CanColorBeModified();           // 0x40B360
    void TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e, bool f,
                          bool g);       // 0x3FD328
};
STATIC_ASSERT(ESubModelShader_size, sizeof(ESubModelShader) == 0x84);

// What ESubModel's tree holds: our name. Wii's CreateQuadTrees fills it.
class ESubModelQuadTree {
public:
    u8 pad_0x0[0x50];
    // vptr 0x50
    virtual ~ESubModelQuadTree();
};

// Wii: EQuadTree, the boxes a ray cast tests before a submodel's triangles.
class EQuadTree {
public:
    void SetQuadTreeSMS(ESubModelShader *shader); // 0x400720
    void UpdateActualBoundingBox();               // 0x40BF28
    // Wii's names: the shaders whose boxes the window sees.
    void GetSMSListForFrustumVisibility(class E3DWindow *window, TArray<u32, TArrayDefaultAllocator> &list); // 0x40BFB8
    void GetSMSListForFrustumVisibility(class E3DWindow *window, TArray<u32, TArrayDefaultAllocator> &list,
                                        TArray<u32, TArrayDefaultAllocator> &other,
                                        TArray<struct EVec3, TArrayDefaultAllocator> &points); // 0x40C070
};

// Wii: ESubModel, one part of a model.
class ESubModel {
public:
    TArray<ESubModelShader, TArrayERModelAllocator> mShaders; // 0x00
    u32 field_0xc;            // 0x0C
    u32 field_0x10;           // 0x10
    ERedBlackTree mQuadTrees; // 0x14

    ESubModel();  // 0x409B98
    ~ESubModel(); // 0x409BD0

    void CreateQuadTrees();         // 0x3F8E58
    void DelRefSubResources();      // 0x409C80
    void AddRefSubResources();      // 0x409CE0
    int TryIncrementSubResources(); // 0x409D40
    void Draw(ERC *erc);            // 0x409DE0
    void DrawGeometry(ERC *erc);    // 0x409EC8
    void DrawAsShadow(ERC *erc);    // 0x409F70
    void DrawWireFrame(ERC *erc);   // 0x40A050
    void BuildDisplayList(bool a, const char *name, bool b, f32 c, f32 d);    // 0x40A0C0
    void BuildDisplayList(ESMBuildDisplayListData *data);                     // 0x40A170
    void GetMinMaxX(f32 *min, f32 *max); // 0x40A1E0
    bool BuildDisplayListStripsMorph();  // 0x40A260
    void ResetStripsMorph();             // 0x40A2C8
    int ApplyMorphTargetsToStripsMorph(f32 *browseWeights, f32 *userWeights); // 0x40A328
    void ApplyLatticesToStripsMorph();   // 0x40A3C0
    void AllocateMorphTargetArray(u32 browseCount, u32 regionCount);          // 0x40A420
    bool RegisterCurrentBrowseMorphTarget(ESubModel *target, int index);      // 0x40A4A0
    void UnregisterCurrentBrowseMorphTarget(int index);                       // 0x40A538
    void UnregisterUserSelectedMorphTarget(int index);                        // 0x40A5A8
    void PromoteCurrentBrowseMorphTarget(int *indices, int region);           // 0x40A618
    void CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator> *lattices); // 0x40A6A0
    void FreeLatticeResource();    // 0x40A710
    void FreeStripResource();      // 0x40A770  our name
    void FreeMorphStripResource(); // 0x40A7D8  our name
    bool HasModifiableColor();     // 0x40A838
    void TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e, bool f,
                          bool g); // 0x40A8B0
};
STATIC_ASSERT(ESubModel_size, sizeof(ESubModel) == 0x20);

#endif
