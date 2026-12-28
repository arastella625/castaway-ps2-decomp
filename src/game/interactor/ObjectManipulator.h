#ifndef GAME_INTERACTOR_OBJECTMANIPULATOR_H
#define GAME_INTERACTOR_OBJECTMANIPULATOR_H

#pragma interface

#include "game/interactor/RayManipulator.h"
#include "game/simulator/core/cXObject.h"

class ObjSelector;
class cXMTObject;

namespace UISimulatorSupport {
class FireMarshall;
}

namespace InteractorModule {

// Wii: PlacementData, where an object goes besides its tile.
struct PlacementData {
    s16 mObjectID; // 0x00  the object whose slot takes it
    s16 mSlot;     // 0x02
    int mInSlot;   // 0x04
    int field_0x8; // 0x08

    PlacementData() : mObjectID(0), mSlot(0), mInSlot(0), field_0x8(0) {}
};

// Wii: PlacementObject, the object a grab or place tool carries. The Wii constructor sets two
// words, an FTilePt, a byte and another FTilePt (0x1C bytes; 0x20 here, where ObjectManipulator
// uses 0x1b0). Its destructor is not virtual: the manipulators' destructors call it directly
// with 2.
class PlacementObject {
public:
    cXObject *mObject;      // 0x00  Wii ObjectIsInHand, GetObjectInHand
    cXMTObject *mGridObject; // 0x04  the copy that shows where it would stand
    FTilePt mStartTile;     // 0x08  where it stood when it was grabbed
    s16 mStartDirection;    // 0x10  and which way it faced: ResetDirection
    int field_0x14;         // 0x14  Wii byte +0x12; ClearDrawOverride clears it
    FTilePt mDrawTile;      // 0x18  ClearDrawOverride sets it to FTilePt(-1000). Name ours.

    PlacementObject();
    ~PlacementObject();  // 0x179620
    // Wii: Rotate(RotateDirection): 1 for EICMD_CURSOR_ROTATE_CW, 0 for CCW.
    void Rotate(int direction); // 0x15DAB0
    cXObject *GetObjectInHand(); // 0x178B50, Wii's name
    void Initialize();   // 0x179A70  Wii: GrabManipulator::OnStart calls it
    int CreateNewPlacementObjectFromGuid(u32 guid, u8 color); // 0x179648
    int GrabExistingObjectInstanceFromId(s16 id);             // 0x15D1F0
    cXMTObject *CreateGridTile(ObjSelector *selector);        // 0x179750
    int InitializeGridObject(cXMTObject *object);             // 0x1797D0
    void AssignOffsetsToGridObject(cXMTObject *grid, cXObject *object); // 0x179828
    void CreateGridObject(const FTilePt &tile, cXObject *object); // 0x15D380
    int SetObjectColor(cXObject *object, u8 color);           // 0x15D0D8
    inline void AssignOffsetsInline(cXMTObject *grid, cXObject *object);
    void Pickup();       // 0x1798D0
    inline void PickupInline();
    void Reset();        // 0x15D878
    void ResetLocation(); // 0x15E080
    int Destroy();       // 0x15D7D0
    int Drop(PlacementData *data);                            // 0x15D720
    void Place(const FTilePt &tile, PlacementData &data);      // 0x15D5E8
    int IsLegalToPlaceAtLocation(FTilePt &tile, PlacementData &data); // 0x179970
    inline int IsLegalInline(FTilePt &tile, PlacementData &data);
    void SetShaderToValidState(bool valid); // 0x15E498
    int CanObjectBeDestroyed();     // 0x179AA0
    void ResetDirection();          // 0x179AC8
    void SetDirection(int direction); // 0x179B08
    // Wii: all inlined on PS2.
    cXObject *GetObjectInHandInline() { return mObject; } // the same, inlined (the manipulators)
    s16 GetOriginalDir() const { return mStartDirection; }
    int GetDrawOverrideFlag(); // 0x178B48
    const FTilePt &GetOverrideLocation() const { return mDrawTile; }
    void ClearDrawOverride()
    {
        field_0x14 = 0;
        mDrawTile = FTilePt(-1000);
    }
    static void DestroyGridObject(cXMTObject *&object);
};

cXObject *CreateObjectFromGUID(u32 guid); // 0x178338, Wii's name

// Wii: ObjectManipulator, the base of the grab and place tools. PS2 vtable 0x4B1170.
// Its fields after RayManipulator's are PS2 = Wii - 0x14 where both are known.
class ObjectManipulator : public RayManipulator {
public:
    // Wii: ObjectManipulatorParams, InteractorParams with a word and a byte (Wii's assignment
    // operator); the byte is a word here.
    class ObjectManipulatorParams : public InteractorParams {
    public:
        UISimulatorSupport::FireMarshall *mFireMarshall; // 0x14  Wii too
        int field_0x18;      // 0x18  Wii byte +0x18

        ObjectManipulatorParams() : mFireMarshall(0), field_0x18(0) {}
    };

    // Wii +0x1A4: the name the subclasses' OnStart give InteractorInputManager::OpenSession
    // ("Interactor-Placemode"); their OnCreate or OnStart set it.
    const char *mSessionName; // 0x18c
    PlacementObject mPlacement; // 0x190  Wii +0x1A8
    // UpdateOverlapIntersection keeps the centre of the nearest overlapping object while the
    // flag is set.
    EVec3 mOverlapPos;       // 0x1b0  Wii +0x1C4
    f32 mOverlapDistSq;      // 0x1bc  Wii +0x1D0
    int mTrackOverlap;       // 0x1c0  Wii byte +0x1D4
    EVec3 mGrabOffset;       // 0x1c4  Wii +0x1D8; UpdateObjectGrabOffset
    int field_0x1d0;         // 0x1d0  Wii byte +0x1E4; while 0, a grab turns the camera to the object first
    int mReturning;          // 0x1d4  Wii byte +0x1E5: the cursor goes to the placement's mDrawTile. Name ours
    int mReturnFrames;       // 0x1d8  Wii +0x1E8: how many frames more. Name ours
    FTilePt mLastTile;       // 0x1dc  Wii +0x1EC: where Update last put the object; turning it sets 0, 0. Name ours
    int field_0x1e4;         // 0x1e4  Wii byte +0x1F4; OnStop leaves blueprint mode when set
    int field_0x1e8;         // 0x1e8  Wii byte +0x1F5
    int mMoved;              // 0x1ec  Wii byte +0x1F6; set when the first axis moves

    inline ObjectManipulator(); // ObjectManipulatorInline.h
    virtual ~ObjectManipulator();
    virtual void OnCreate();
    virtual void OnDestroy();
    virtual void OnStart(const InteractorParams *params);
    virtual void OnStop();
    virtual void Update(float seconds);
    virtual void UpdateObjectHighlights(EIObjectMan *man);

    PlacementObject *GetPlacementObject();
    int GetIsCursorModelEnabled() const; // 0x178E20  reads mTrackOverlap
    int LockCursorToObject();    // 0x178D88
    int ResetGrab();             // 0x15AEA8
    int GradualCenterToObject(); // 0x15B010
    virtual void OnCommandReleased(InteractorInputManager::InteractorCommand command);
    virtual void OnCommandUpdate(InteractorInputManager::InteractorCommand command, float value);
    virtual void UpdateOverlapIntersection(OverlapData *data);
    virtual void PreDraw(InteractorVisualizer &visualizer);
    virtual void Draw(InteractorVisualizer &visualizer);
    virtual void UpdateObjectGrabOffset(const EVec3 &offset);

    static UndoRedoCommand m_UndoRedoCommand; // 0x50AC10, Wii's name
};

}

#endif
