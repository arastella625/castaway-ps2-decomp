#ifndef GAME_CAS_CASSCENE_H
#define GAME_CAS_CASSCENE_H

#pragma interface

#include "common/EVec3.h"
#include "common/types.h"
#include "game/cas/CasListener.h"
#include "game/simulator/core/Behavior.h"
#include "game/simulator/core/Lot.h"

class AmbientScorePlayer;
class E3DWindow;
class EMidLotInstance;
class ERC;
class ERLevel;

// Wii: CasScene, the room Create-a-Sim is drawn in: its level, camera, light and music. Two
// bases: IConsoleUnknown, whose vptr is the object's first word, and CasListener at +4. PS2
// vtables 0x4ACA10 (its own, three IConsoleUnknown slots first) and 0x4AC9A8 (CasListener's,
// its entries adjusted by -4). The slots after the third are in the Wii's order.
class CasScene : public IConsoleUnknown, public CasListener {
public:
    int mRefCount;               // 0x0c  AddRef, Release
    ERLevel *mLevel;             // 0x10
    EVec3 mCameraPos;            // 0x14
    EVec3 mCameraTarget;         // 0x20
    f32 mMoveProgress;           // 0x2c  0 to 1 between two camera angles; 1 is at rest
    f32 mMoveDelay;              // 0x30  seconds before a move starts
    f32 mZoom;                   // 0x34  0 to 1, the right stick's up and down at rest
    u32 mCameraAngle;            // 0x38  an index into m_cameraAngles
    u32 mLastCameraAngle;        // 0x3c
    f32 mFieldOfView;            // 0x40  degrees
    AmbientScorePlayer *mAmbientScore; // 0x44
    GameTime mTime;              // 0x48
    int mTimeStep;               // 0x4c  seconds per frame
    int mAdvanceTime;            // 0x50
    int mUpdated;                // 0x54  DoFirstUpdate has run
    EVec3 mFromPos;              // 0x58
    EVec3 mToPos;                // 0x64
    EVec3 mZoomPos;              // 0x70
    EVec3 mZoomTarget;           // 0x7c
    EVec3 mFromTarget;           // 0x88
    EVec3 mToTarget;             // 0x94
    f32 mMoveTime;               // 0xa0
    f32 mNearPlane;              // 0xa4
    f32 mFarPlane;               // 0xa8
    E3DWindow *mWindow;          // 0xac

    CasScene(); // 0x1289F8

    // IConsoleUnknown
    virtual int QueryInterface(u32 id, void **out); // 0x142A90
    virtual int AddRef();                           // 0x142AF0
    virtual int Release();                          // 0x142B00
    // Its own
    virtual void Update(f32 dt);                                                // 0x128B50
    virtual void Draw(ERC *erc);                                                // 0x1438B8
    virtual void ApplyLighting(ERC *erc, const EVec3 &position, bool boost); // 0x128C50
    virtual void Reload() = 0;
    virtual bool GetObjectPosition(u32 index, EVec3 &position, f32 &rotation);  // 0x143A80
    virtual u32 MapSimIndexToCrewPosition(u32 index);                           // 0x142B48
    virtual void GetSimOrient(u32 index, EMat4 &orient);                        // 0x142B50
    virtual void PlayClosingSequence();                                         // 0x142B70
    virtual int IsClosingSequenceComplete();                                    // 0x142B78
    virtual int IsClosingSequenceStarted();                                     // 0x142B80
    virtual void PauseSequence();                                               // 0x142B88
    virtual void UnpauseSequence();                                             // 0x142B90
    virtual f32 GetSceneFade();                                                 // 0x142B98
    virtual EMidLotInstance *GetPropForSim(u32 index);                          // 0x142BA8
    virtual int GetPropBoneForSim(u32 index);                                   // 0x142BB0
    virtual void DrawRoom(ERC *erc, const EMat4 &orient);                       // 0x142BB8
    virtual int GetRoomID() const = 0;
    virtual const char *GetAmbientScoreName() const = 0;
    virtual int GetMirrorCorners(EVec3 *corners) const = 0;
    virtual const char *GetSceneName() const = 0;
    virtual u32 GetRoomModelId() const = 0;
    virtual void DoFirstUpdate();                                               // 0x142BC0
    // CasListener
    virtual ~CasScene();                                                        // 0x143738
    virtual void SetMediator(CasMediator *mediator);                            // 0x1438B0
    virtual void HandleEventChangeFocus(const CasEventChangeFocus &event);      // 0x129B30

    void RepositionCamera(u32 angle, f32 time, f32 delay);    // 0x1292E0  Wii's name
    void UpdateCamera(f32 dt);                                // 0x129610  Wii's name
    void SetUpWindow(ERC *erc);                               // 0x129A40
    void Init();                                              // 0x143808
    void SetProjectionParams(f32 fieldOfView, f32 nearPlane, f32 farPlane); // 0x143950
    void InitCamera(u32 angle);                               // 0x143960
    // Wii: a function, inlined on PS2 (CAFTarget::HandleCAS): a move has started and not ended.
    bool IsCameraMoving() const { return mMoveProgress < 1.0f && mMoveDelay <= 0.0f; }

    // One camera angle: where it is and what it looks at.
    struct CameraAngle {
        f32 position[3];
        f32 target[3];
    };
    static const CameraAngle m_cameraAngles[9]; // 0x4A9538  Wii's name
};

#endif
