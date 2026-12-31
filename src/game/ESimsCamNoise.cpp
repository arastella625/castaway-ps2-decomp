#include "game/interactor/CameraManager.h"
#include "game/ESimsCamMath.h"
#include "game/simulator/core/Lot.h"

extern u32 _framecount;

f32 SignedRndf();

// Wii: __eq__5EVec4CFRC5EVec3.
static inline bool operator==(const EVec4 &a, const EVec3 &b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == 1.0f;
}

// Where the shake that is on moves the eye. A shake either has an animation or goes from one random
// point to the next, turning towards it a little every frame.
EVec3 ESimsCam::ApplyNoise(const EVec3 &eye, const EVec3 &target, const EVec3 &up)
{
    for (int i = 0; i < 7; i++) {
        if (mParams->field_0xd0[i]) {
            mNoise = (CameraNoiseSetting)i;
            if (mParams->mNoiseEnabled[i] && mNoiseAnims[i]) {
                if (GetNoiseAnimator()->GetTrackAnimId((eTrackFlags)1) != mNoiseAnims[mNoise]) {
                    GetNoiseAnimator()->StopAllTracks();
                    GetNoiseAnimator()->SetTrackAnim((eTrackFlags)1, mNoiseAnims[mNoise], -1, -1.0f, 0);
                }
            }
            break;
        }
    }
    if (mNoise == -1 || gSimulator->IsPausedAtAllOutOfLine()) {
        field_0x684 = EVec3(0.0f);
        field_0x690 = EVec3(0.0f);
        field_0x69c = EVec3(0.0f);
        field_0x6b8 = 0.0f;
        field_0x6bc = 0.0f;
        return eye;
    }
    EVec3 offset(0.0f);
    if (!mParams->mNoiseEnabled[mNoise]) {
        if (mParams->field_0xf0[mNoise] == EVec3(0.0f)) {
            field_0x684 = EVec3(0.0f);
            field_0x690 = EVec3(0.0f);
            field_0x69c = EVec3(0.0f);
            field_0x6b8 = 0.0f;
            field_0x6bc = 0.0f;
            return eye;
        }
        if (field_0x6b8 >= mParams->field_0xf0[mNoise].w) {
            field_0x69c += field_0x684 * field_0x6bc;
            EVec3 next;
            next.x = SignedRndf() * mParams->field_0xf0[mNoise].x;
            next.y = SignedRndf() * mParams->field_0xf0[mNoise].y;
            next.z = SignedRndf() * mParams->field_0xf0[mNoise].z;
            field_0x690 = next - field_0x69c;
            field_0x6bc = Mag(field_0x690);
            Normalize(field_0x690);
            field_0x6b8 = 0.0f;
        }
        field_0x684 += field_0x690 * mParams->field_0x160[mNoise];
        Normalize(field_0x684);
        EVec3 step = field_0x684 * field_0x6bc;
        field_0x6b8 += _dt;
        f32 part = field_0x6b8 / mParams->field_0xf0[mNoise].w;
        if (part > 1.0f)
            part = 1.0f;
        offset = field_0x69c + step * part;
    } else if (GetNoiseAnimator()->GetTrackAnimId((eTrackFlags)1)) {
        EMat4 mat;
        mat.Id();
        GetNoiseAnimator()->Update(0, 0, EVec3(1.0f));
        GetNoiseAnimator()->Compute(mat, _framecount);
        if (GetNoiseAnimator()->mNodeMatrices)
            offset = (*GetNoiseAnimator()->mNodeMatrices)[3];
    }
    return eye + offset;
}
