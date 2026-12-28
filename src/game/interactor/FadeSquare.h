#ifndef GAME_INTERACTOR_FADESQUARE_H
#define GAME_INTERACTOR_FADESQUARE_H

#include "common/EVec3.h"
#include "engine/manager/EModelManager.h"
#include "engine/resource/ERModel.h"

// Wii: FadeSquare, one of the ten tiles SimInteractor lights where the cursor was and lets
// fade. 0x1C bytes.
class FadeSquare {
public:
    enum { kModelId = 0x967660EA };

    EVec3 mPos;        // 0x00
    ERModel *mModel;   // 0x0c
    f32 mFade;         // 0x10  ShouldDraw wants it above 0
    int mStopped;      // 0x14  Wii byte: StopDraw and StartFade set it, and Update then fades
    int mGrowing;      // 0x18  Wii byte: StartDraw's bool. Draw shrinks while it is set. Name ours

    FadeSquare()
    {
        mModel = (ERModel *)_modelman.AddRefAsync(kModelId);
        StopDraw();
    }
    ~FadeSquare()
    {
        if (mModel)
            mModel->DelRef();
        else
            _modelman.DelRefAsync(kModelId, 1);
    }
    bool ShouldDraw();       // 0x17A670
    void Draw(class ERC *rc, EVec3 &color); // 0x1635C8
    void StopDraw();         // 0x17A660
    void StopDrawInline()
    {
        mStopped = 1;
        mFade = 0.0f;
    }
    // Wii's names, inlined on PS2 (SimInteractor::Update).
    EVec3 &GetPos() { return mPos; }
    void StartDraw(EVec3 &pos, bool growing)
    {
        mPos = pos;
        mFade = 0.5f;
        mStopped = 0;
        mGrowing = growing;
    }
    void StartFade() { mStopped = 1; }
    void Update(f32 seconds)
    {
        if (!mModel)
            mModel = (ERModel *)_modelman.GetRef(kModelId);
        if (mStopped) {
            mFade -= seconds;
            if (mGrowing && mFade <= 0.0f) {
                mGrowing = 0;
                mFade += 0.5f;
            }
        }
    }
};

#endif
