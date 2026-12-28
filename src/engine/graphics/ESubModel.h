#ifndef ENGINE_GRAPHICS_ESUBMODEL_H
#define ENGINE_GRAPHICS_ESUBMODEL_H

#include "base/core/ERedBlackTree.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "base/core/MdfData.h"
#include "engine/graphics/BSplineVolume.h"
#include "engine/graphics/ERShader.h"
#include "engine/resource/ResourceTArray.h"

class EDL;
class EFile;
class EResource;
class ERC;
class ERLevel;
class ERModel;

// Wii: ESMBuildDisplayListData, what ERModel::FinishLoad hands down. The field names are ours.
struct ESMBuildDisplayListData {
    const char *mName; // 0x00  "N/A"
    MdfData *mMdf;     // 0x04
    f32 mMinX;         // 0x08
    f32 mMaxX;         // 0x0C
    u32 mSize;         // 0x10  the display lists' total
};

// Wii: ESMSStrip, one triangle strip. The field names are ours.
struct ESMSStrip {
    s16 *mPositions;     // 0x00  four to a vertex, or four floats without flag 0x10
    void *field_0x4;     // 0x04  the texture coordinates
    void *field_0x8;     // 0x08  the normals, four bytes each
    void *field_0xc;     // 0x0C  the colours
    void *field_0x10;    // 0x10  the bone weights, four bytes to a vertex
    void *field_0x14;    // 0x14  indices
    void *field_0x18;    // 0x18  more of them, from version 0x3F
    s16 *mMorphDeltas[4]; // 0x1C  the morph deltas, eight bytes to a vertex
    u32 mVertexCount;    // 0x2C
    u32 mIndexCount;     // 0x30
    u8 pad_0x34[8];
    void *field_0x3c;    // 0x3C  a block of the main heap's, from version 0x41
    u8 mBones[4];        // 0x40
    u16 field_0x44;      // 0x44  mIndexCount, or mVertexCount without indices
    u8 field_0x46;       // 0x46
    u8 mNumBones;        // 0x47
    int field_0x48;      // 0x48
    u8 field_0x4c;       // 0x4C

    ESMSStrip();
};
STATIC_ASSERT(ESMSStrip_size, sizeof(ESMSStrip) == 0x50);

// The first of mPositions' two forms, and the second. Our names.
struct ESMSPosition16 {
    s16 x, y, z;
    u16 mFlags;
};
struct ESMSPosition32 {
    f32 x, y, z;
    u32 mFlags;
};
struct ESMSNormal {
    u8 x, y, z, w;
};

// ESubModelShader.cpp has these; declared here so the first use does not instantiate them.
template <> TArray<ESMSStrip, TArrayERModelAllocator>::TArray();
template <> TArray<ESMSStrip, TArrayERModelAllocator>::~TArray();
template <> void TArray<ESMSStrip, TArrayERModelAllocator>::FreeAll();
template <> void TArray<ESMSStrip, TArrayERModelAllocator>::SetSize(int count, int capacity); // 0x401568

// A vertex inside a lattice. Our names.
struct ESMLatticeVert {
    EVec3 mParameter; // 0x00
    u32 mVertex;      // 0x0C  the strip in the high half, the vertex in the low
    int mCell;        // 0x10
};

// How one lattice bends a submodel: our name.
struct ESMLattice {
    BSplineVolume *mVolume;          // 0x0
    int mNumVerts;                   // 0x4
    ESMLatticeVert *mParameterVerts; // 0x8
};

// Wii: RaycastLastHit, where the last ray cast hit; the next one tries that place first. The field
// names are ours.
class RaycastLastHit {
public:
    int field_0x0;
    int field_0x4;
    int field_0x8;
    int field_0xc;
    int mStrip;  // 0x10  -1 for none
    int mVertex; // 0x14  the triangle's last
    int field_0x18;
    int mFlags;  // 0x1C  that vertex's
    EVec3 field_0x20;
    int mValid;  // 0x2C

    // Wii's names. The corners of the two triangles hit, and the corners they share: how many,
    // copied to `shared`.
    static void ExtractVertexData(RaycastLastHit a, RaycastLastHit b, EVec3 *aCorners,
                                  EVec3 *bCorners, ERLevel *level); // 0x3F8F38
    static int CoincidenceTest(RaycastLastHit a, RaycastLastHit b, EVec3 *shared,
                               ERLevel *level); // 0x3F9260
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
    EResource *field_0x20; // 0x20
    f32 mMipMapBias;   // 0x24
    u32 field_0x28;    // 0x28
    TArray<ESMSStrip, TArrayERModelAllocator> mStripsMorph; // 0x2C
    ESubModelShader **mUserTargets;   // 0x38  Wii: the user-selected morph targets, two to a region
    u8 mNumUserTargets;               // 0x3C
    ESubModelShader **mBrowseTargets; // 0x40  Wii: the current browse morph targets
    u8 mNumBrowseTargets;             // 0x44
    ESMLattice *mLattices;            // 0x48
    int mNumLattices;                 // 0x4C
    EVec3 field_0x50;                 // 0x50
    EVec3 field_0x5c;                 // 0x5C
    int field_0x68;                   // 0x68
    int field_0x6c;                   // 0x6C  CreateQuadTrees does nothing when the first one's is negative
    f32 field_0x70;                   // 0x70
    f32 field_0x74;                   // 0x74
    EVec2 field_0x78;                 // 0x78
    int mIndex;                       // 0x80

    ESubModelShader();                                        // 0x3F94D8
    ~ESubModelShader() { Deallocate(); }
    ESubModelShader &operator=(const ESubModelShader &other); // 0x4018D0

    // Each reader comes twice: from a file, and from a block of memory, returning how much it used.
    void ReadPositions(EFile *file, ESMSStrip *strip, bool weighted);   // 0x3F9708
    int ReadPositions(u8 *buffer, ESMSStrip *strip, bool weighted);   // 0x3F9870
    void ReadNormalsOld(EFile *file, ESMSStrip *strip);                 // 0x3F99D8
    void ReadWeights(EFile *file, ESMSStrip *strip, bool weighted);     // 0x3F9AC8
    int ReadWeights(u8 *buffer, ESMSStrip *strip, bool weighted);     // 0x3F9C18
    void ReadMorphDeltas(EFile *file, ESMSStrip *strip);                // 0x3F9D78
    int ReadMorphDeltas(u8 *buffer, ESMSStrip *strip);                // 0x3F9F30
    int ReadIndices(EFile *file, ESMSStrip *strip, int version);        // 0x3FA0F0
    void Read(EFile *file, int version);                                // 0x3FA220
    int Read(u8 *buffer, int version);                                // 0x3FA888
    int CreateLatticeList(TArray<BSplineVolume, TArrayERModelAllocator> *lattices); // 0x3FBBD8
    void AllocateLatticeParameterVerts();                                           // 0x3FBE50
    inline void ResetStripsMorphInline();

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
    int BuildDisplayListStripsMorph();  // 0x3FB090
    int ApplyMorphTargetsToStripsMorph(f32 *browseWeights, f32 *userWeights);  // 0x3FB608
    void ApplyLatticesToStripsMorph();  // 0x3FC3C8
    void CreateLatticeParameterVerts(TArray<BSplineVolume, TArrayERModelAllocator> *lattices); // 0x3FC040
    void BuildDisplayList(ESMBuildDisplayListData *data);                      // 0x3FC7B0
    void BuildDisplayList(bool a, const char *name, bool b, f32 c, f32 d);     // 0x3FCDD8
    void GetMinMaxX(f32 *min, f32 *max); // 0x40B2A8
    bool CanColorBeModified();           // 0x40B360
    void TransformModelUV(const EVec2 &a, const EVec2 &b, u32 c, const EVec2 &d, const EVec2 &e, bool f,
                          bool g);       // 0x3FD328
    bool RaycastIntersectionStripLast(ESMSStrip *strip, const EVec3 &from, const EVec3 &ray, EVec3 &hit,
                                      f32 &distance, RaycastLastHit *last); // 0x3FDB78
    bool RaycastIntersectionStrip(ESMSStrip *strip, const EVec3 &from, const EVec3 &ray, EVec3 &hit,
                                  f32 &distance, bool any, RaycastLastHit *last); // 0x3FDD20
    bool RaycastIntersection(const EVec3 &from, const EVec3 &ray, EVec3 &hit, f32 &distance, bool any,
                             bool notLast, RaycastLastHit *last); // 0x40B370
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
    u8 pad_0x0[0x54];

    EQuadTree(const EVec3 &min, const EVec3 &max); // 0x4002B8
    // Wii's name: the shaders whose boxes the ray crosses.
    void GetSMSListForRayIntersection(EVec3 from, TArray<ESubModelShader *, TArrayDefaultAllocator> &list); // 0x400C58
    void SetQuadTreeSMS(ESubModelShader *shader); // 0x400720
    void UpdateActualBoundingBox();               // 0x40BF28
};

// Wii: ESubModel, one part of a model.
class ESubModel {
public:
    TArray<ESubModelShader, TArrayERModelAllocator> mShaders; // 0x00
    u32 field_0xc;            // 0x0C
    ERModel *field_0x10;      // 0x10  the model it belongs to
    ERedBlackTree mQuadTrees; // 0x14

    ESubModel();  // 0x409B98
    ~ESubModel(); // 0x409BD0

    void Read(EFile *file, int version); // 0x3F8C70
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
    // Tries the last shader hit first, unless notLast. Without any it looks for the nearest hit.
    bool RaycastIntersection(const EVec3 &from, const EVec3 &ray, const EVec3 &dir, EVec3 &hit, f32 &distance,
                             bool any, bool notLast, RaycastLastHit *last); // 0x40A980
};
STATIC_ASSERT(ESubModel_size, sizeof(ESubModel) == 0x20);

#endif
