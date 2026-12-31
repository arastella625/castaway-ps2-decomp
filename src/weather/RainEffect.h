#ifndef WEATHER_RAINEFFECT_H
#define WEATHER_RAINEFFECT_H

#include "common/EVec2.h"
#include "common/types.h"
#include "engine/manager/EAnimManager.h"
#include "engine/resource/ERModel.h"
#include "game/level/EMidLotInstance.h"

class ERAnim;
class ERC;

// The label after a do/while(0) is aligned to eight bytes, and in the game every one of these is,
// so this was a macro. Name ours.
#define RELEASE_RESOURCE(resource)                                                             \
    do {                                                                                       \
        if (resource) {                                                                        \
            resource->DelRef();                                                                \
            resource = 0;                                                                      \
        }                                                                                      \
    } while (0)

// Wii: RainEffect (weather/unity), the falling rain: one animated model that is drawn many
// times around the camera. 0xB0 bytes. Field names ours.
class RainEffect {
public:
    EMat4 mMatrix;              // 0x00
    ERModel *mModel;            // 0x40
    f32 mRadius;                // 0x44  the model's, scaled; 15 until it is there
    EResource *mCharacter;      // 0x48
    EResource *mAnim;           // 0x4c
    MidLotObject mObject;       // 0x50  what the instance is made from
    EMidLotInstance *mInstance; // 0x8c  0 until all three resources are loaded
    // The animation of a new rain rate, while it loads.
    u32 mNextAnimID;            // 0x90
    EResource *mNextAnim;       // 0x94
    f32 mBlendTime;             // 0x98
    EVec2 mHouseOffset;         // 0x9c
    // To 0xb0: the matrix is aligned to 16.

    // Wii's names; inlined on PS2 (WeatherManager::Update).
    void Update()
    {
        if (mInstance)
            mInstance->Update();
    }
    void DoAnimation()
    {
        if (mInstance)
            mInstance->DoAnimation();
    }

    void *operator new(unsigned int size)
    {
        return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
    }
    void operator delete(void *block) { MainHeap()->Free(block); }

    RainEffect(u32 modelID, u32 characterID, u32 animID); // 0x3517A8
    // Wii: a function; inlined on PS2 (WeatherManager::Suspend).
    ~RainEffect()
    {
        RELEASE_RESOURCE(mAnim);
        RELEASE_RESOURCE(mModel);
        RELEASE_RESOURCE(mCharacter);
        if (mInstance) {
            mInstance->SafeDelete();
            mInstance = 0;
        }
        if (mNextAnim) {
            RELEASE_RESOURCE(mNextAnim);
        } else if (mNextAnimID) {
            _animman.EResourceManager::DelRefAsync(mNextAnimID, 1);
            mNextAnimID = 0;
        }
    }
    // Wii: a function; inlined on PS2 (WeatherManager::SetRainLevel).
    void SetRainRate(u32 animID, f32 blendTime)
    {
        if (animID != mObject.mAnimID && animID) {
            mNextAnimID = animID;
            mBlendTime = 0.0f > blendTime ? 0.0f : blendTime;
            _animman.EResourceManager::AddRefAsync(mNextAnimID);
        }
    }
    int UpdateAssetLoad();     // 0x351928
    void Draw(ERC *erc);       // 0x351A68
    void SetWindAcceleration(); // 0x351F30
    int CreateRainInstance();  // 0x356420
    // Wii's name: that far ahead of the camera on the ground, in the house's tiles.
    EVec2 GetPositionInFrontOfCamera(f32 distance); // 0x352218
    void SetRainShaderState(); // 0x3564D8
};

#endif
