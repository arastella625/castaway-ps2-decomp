#ifndef GAME_INTERACTOR_INTERACTOR_H
#define GAME_INTERACTOR_INTERACTOR_H

#pragma interface

#include "base/core/ERedBlackTree.h"
#include "common/types.h"
#include "base/core/EContainerStream.h"
#include "common/EBound3.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "engine/utility/Fade.h"
#include "game/simulator/core/cXObject.h"
#include "game/interactor/InteractorInputManager.h"

class ESimsCam;
class ERC;
class ERShader;
class EHouse;
class EIObjectMan;
class ENodeList;
class ERLevel;
class ISimInstance;
class Interaction;
class cXObject;

namespace InteractorModule {

// Wii: EVec3::operator[](int), which ClampPosToLot calls for each component.
inline f32 &Component(EVec3 &v, int i) { return (&v.x)[i]; }

class InteractorInfo;
class InteractorVisualizer;

// Wii: the same; the strings name the commands.
const char *Debug_GetNameFromCommand(InteractorInputManager::InteractorCommand command); // 0x1775A0

// Wii: GridSegment, up to 64 by 64 tiles of the blueprint grid with a texture of their own. Field
// names ours: the first and last tile each way, counted from 1.
struct GridSegment {
    int mFirstY;             // 0x00
    int mLastY;              // 0x04
    int mFirstX;             // 0x08
    int mLastX;              // 0x0c
    ERShader *mShader;       // 0x10

    inline GridSegment(); // both in BluePrintGrid.cpp
    inline ~GridSegment();
    ERShader *GetERShader() { return mShader; } // Wii's name
};

// Wii: BluePrintGrid, the grid drawn in blueprint mode: a texture with one texel a tile that
// shows where the object in hand can go. Field names ours.
class BluePrintGrid {
public:
    int mYSize;             // 0x00  in tiles, without the outer edge
    int mXSize;             // 0x04
    int mColumns;           // 0x08  segments along y
    int mRows;              // 0x0c  and along x
    int mSegmentCount;      // 0x10
    GridSegment *mSegments; // 0x14

    BluePrintGrid();  // 0x16D810
    ~BluePrintGrid(); // 0x17B980

    void Draw(ERC *rc); // 0x16DEF8
    void InitializeShader(ERShader *shader, char *name); // 0x16DA18
    void BuildTextures();     // 0x16DC08

    static const u8 m_Colors[8][4]; // 0x4B09F0  Wii's names, all four
    static u32 m_Palette[7];        // 0x5B7ED0
    static int m_bGridModeHasChanged; // 0x4920B0  Wii's names, both
    static cXObject *m_pObjectInHand; // 0x4920B4
    static void SetObjectInHand(cXObject *object)
    {
        m_pObjectInHand = object;
        m_bGridModeHasChanged = 1;
    }
};

// Wii: Interactor, the base of the player's cursor modes (Sim, social, build manipulators).
// No base class, so the vptr is last (0x68). Fields from the Wii constructor: up to 0x30
// PS2 = Wii - 4; Wii's bytes at 0x30 and 0x31 are words on PS2, which brings the two back
// in step at 0x34, and Wii's EVec2 at 0x44 does not exist on PS2 (so PS2 = Wii - 8 after it).
// PS2 vtable 0x4B1600: the inline destructor stores it.
class Interactor {
public:
    class OverlapData;
    class InteractorParams;
    class CallbackData;

    u32 mPlayer;              // 0x00  OnStart copies it from the params; indexes the visualizer
    ESimsCam *mCamera;        // 0x04  Wii AttachCamera, GetAttachedCamera
    EVec3 mPos;               // 0x08
    EVec3 mLastPos;           // 0x14
    EVec3 mSnapPos;           // 0x20  Wii SnapToPos
    int mSnapPending;         // 0x2c  SnapToPos sets it
    int field_0x30;           // 0x30
    EVec2 mAxis[2];           // 0x34  commands 7 and 8
    int field_0x44;           // 0x44  ResetInputState sets it
    int field_0x48;           // 0x48  ResetInputState sets it
    int field_0x4c;           // 0x4c  Wii GetDrawState
    EVec2 mExtents;           // 0x50  Wii SetExtents
    f32 mIdleTime;            // 0x58  Wii ResetIdleTime
    int mInterestFade;        // 0x5c  Wii +0x60: Update passes it to g_pyramidFade (a PyramidFade::InterestFadeType)
    int mBaseCursorState;     // 0x60  Wii SetBaseCursorState (a CURTarget::CursorState)
    int field_0x64;           // 0x64
    // vptr                      0x68

    Interactor(); // 0x14F3F0
    // Inline: the subclasses' destructors end with this vtable store. Copy at 0x175880.
#ifdef INTERACTOR_DESTRUCTOR_OUT_OF_LINE
    virtual ~Interactor();
#else
    virtual ~Interactor() {}
#endif
    virtual void OnCreate() = 0;
    virtual void OnDestroy() = 0;
    virtual void OnStart(const InteractorParams *params) = 0;
    virtual void OnStop() = 0;
    virtual void Update(float seconds) = 0;
    void UpdateOutOfLine(float seconds); // 0x177340  its copy, which DirectInteractor::Update calls
    virtual void AttachCamera(ESimsCam *value);
    virtual ESimsCam *GetAttachedCamera();
    virtual void GetInteractorInfo(InteractorInfo &info);
    virtual void SetExtents(const EVec2 &extents);
    virtual void UpdateObjectHighlights(EIObjectMan *man);
    virtual void OnCommandPressed(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void OnCommandRepeated(InteractorInputManager::InteractorCommand command, float value);
    virtual void ResetInputState();
    virtual void ResetIdleTime();
    void AddIdleTime(float seconds) { mIdleTime += seconds; } // Wii's name
    virtual float GetSelectionRadius();
    virtual void UpdateOverlapIntersection(OverlapData *data);
    virtual void ExecuteObjectActionMenu(cXObject *a);
    virtual void StopInObjectMenu();
    virtual int ChooseAction(Interaction *a);
    virtual void PreDraw(InteractorVisualizer &visualizer) = 0;
    virtual void Draw(InteractorVisualizer &visualizer) = 0;
    virtual void SnapToPos(const EVec3 &pos);

    u32 GetPlayerId() const { return mPlayer; }
    // Wii: SetBaseCursorState, inlined on PS2 (GrabManipulator::OnStart).
    void SetBaseCursorState(int state) { mBaseCursorState = state; }
    void SetBaseCursorStateOutOfLine(int state); // 0x177590, FloorPainter::OnStart's
    int EitherStickCentered() const;             // 0x177560, Wii's name
    // Wii: NotifyClient, static; inlined on PS2 (FloorPainter::SwapTools).
    static void NotifyClient(int state, CallbackData &data, const InteractorParams &params);
    EVec3 *GetPos() { return &mPos; }
    EVec3 *GetPosOutOfLine(); // 0x177530
    EVec3 &GetSnappedPos() { return mSnapPos; }
    int GetDrawState() const { return field_0x4c; }
    void SetDrawState(int state) { field_0x4c = state; } // Wii's name

    // Wii: s_pBPG, the blueprint grid while one is shown.
    static BluePrintGrid *s_pBPG; // 0x491FD8
};

// Wii: Interactor::InteractorParams, what OnStart gets. Wii's assignment copies the four words
// after its vptr; PS2's vptr is last, so the copy keeps the word at 0x10 (GrabManipulator's
// OnStart restores it after the block copy of its derived params).
class Interactor::InteractorParams {
public:
    int field_0x0;   // 0x00  Wii +0x04
    u32 mPlayer;     // 0x04  Wii +0x08; OnStart copies it to Interactor::mPlayer
    int mUserData;   // 0x08  NotifyClient hands it to the callback
    void (*mCallback)(CallbackData &data); // 0x0c
    // vptr             0x10

    virtual ~InteractorParams() {}
};

// Wii: Interactor::OverlapData, one object the cursor overlaps. The names are ours.
class Interactor::OverlapData {
public:
    const EBound3 *mBound; // 0x00
    cXObject *mObject;     // 0x04

    OverlapData(const EBound3 *bound, cXObject *object) : mBound(bound), mObject(object) {}
};

// Wii: Interactor::CallbackData, what an interactor tells its owner. PS2 vtable 0x4B16F0.
class Interactor::CallbackData {
public:
    int mState;      // 0x00  a ClientNotificationState; for the place tools 0 is placed, 4 and 8
                     //       leave (KFTInteractorManager::HutPlaceModeCallback)
    int mUserData;   // 0x04
    // vptr             0x08

    virtual ~CallbackData() {}
};

inline void Interactor::NotifyClient(int state, CallbackData &data, const InteractorParams &params)
{
    data.mState = state;
    data.mUserData = params.mUserData;
    params.mCallback(data);
}

// Wii: UndoRedoCommand, the last thing a build tool did.
class UndoRedoCommand {
public:
    int mType;      // 0x00  0x65 to 0x6a the grab tool's, 0xc8 (undo) and 0xc9 (redo) the floor tool's
    u32 mGUID;      // 0x04  the object's
    s16 mObjectID;  // 0x08  the one that was put down
    s16 mDirection; // 0x0a
    FTilePt mTile;  // 0x0c  where the object was
    int mFunds;     // 0x14  what it cost

    UndoRedoCommand(); // 0x1772F8
    void Erase();      // 0x177320
    void EraseInline() { memset(this, 0, sizeof(UndoRedoCommand)); }
};

// Wii: InvStock, how many tiles of one floor pattern a floor-painting session holds.
struct InvStock {
    int mIndex;      // 0x0
    int mCount;      // 0x4
};

// Wii: PatternSellCount and FenceSellCount, how many of one wallpaper or wall style a build
// tool sells back.
struct PatternSellCount {
    int mPattern;    // 0x0  the wallpaper's place in the wall set (PCTTarget::calc_wallpaper_value)
    int mCount;      // 0x4
};
struct FenceSellCount {
    int mStyle;      // 0x0  1 is the plain wall, else a FenceData's number (PCTTarget::calc_wall_value)
    int mCount;      // 0x4
};

// Wii: InteractorInfo, what GetInteractorInfo reports: the cursor's x and y, then the extents.
class InteractorInfo {
public:
    EVec2 pos;        // 0x00
    EVec2 extents;    // 0x08

    InteractorInfo() : pos(0.0f, 0.0f), extents(0.0f, 0.0f) {}
};

// Wii: Interactor::Update, the body the subclasses call first; inlined on PS2
// (SocialModeInteractor::Update).
inline void Interactor::Update(float seconds)
{
    mLastPos = mPos;
    g_pyramidFade.SetInterestFade(mInterestFade);
}

}

// Wii: EIObjectMan::TurnOffAllHighlights(player).
class EIObjectMan {
public:
    void TurnOffAllHighlights(u32 player); // 0x34D0D8

    // Wii: EIObjectMan::ISimInstanceHandleGenerator, the next object ID to hand out. PS2 inlines
    // all three; the destructor's store is why ~EIObjectMan zeroes +0x0 after emptying mTree.
    class ISimInstanceHandleGenerator {
    public:
        u32 mNext; // 0x00

        ISimInstanceHandleGenerator() { mNext = 0; }
        ~ISimInstanceHandleGenerator() { mNext = 0; }
        u32 GetNewHandle()
        {
            u32 handle = mNext;
            mNext = handle + 1;
            return handle;
        }
    };

    ISimInstanceHandleGenerator mHandleGenerator; // 0x00
    ERedBlackTree mTree; // 0x04  the lot's ISimInstances by object ID
    EHouse *mHouse;      // 0x10

    // Wii's names.
    EIObjectMan(EHouse *house);                        // 0x34D040
    ~EIObjectMan();                                    // 0x34D088
    void RemoveObjectsFromHouse(ERLevel *level);       // 0x337728
    void GetObjects(ENodeList &list);                  // 0x34D128
    ISimInstance *AddObject(cXObject *object, ERLevel *level); // 0x337538
    u32 GetHandle(const ISimInstance *instance);       // inlined on PS2
    ISimInstance *AllocSimsObjectInstance(cXObject *object); // 0x3377E0
    void FreeSimsObjectInstance(ISimInstance *instance); // 0x34D178
    void Init();                                       // 0x34D080  Wii's name; empty
    void PostLoad();                                   // 0x34D230
    // Wii's name: what the lot's objects cost, in five sums.
    void CountObjects(f32 &a, f32 &b, f32 &c, f32 &d, f32 &e); // 0x337BA0
    void ReOrientHouse(bool a);                        // 0x34D250
    void GetObjectsWithCursorHighlight(u32 flags, TNodeList<ISimInstance *> &objects); // 0x337308
};

#endif
