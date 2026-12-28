#include "common/EGlobal.h"
#include "game/GameData.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/statemachine/ELiveMode.h"

// How much of a sound is left while the player's Sim talks to someone else. The game's value is
// 0.45.
extern f32 g_social_duck; // 0x492460

// Wii: GetSurroundVol. Adds a sound's four speaker volumes, as the camera hears it. While the
// player's Sim is in a conversation (person data 0x15 has the other's ID), the sounds of anyone
// but those two are turned down.
int cBoxX::GetSurroundVol(EVec3 &position, f32 near, f32 far, int &a, int &b, int &c, int &d, int person)
{
    int heard = 0;
    a = 0;
    b = 0;
    c = 0;
    d = 0;
    if (_gd.mLoadInfo && _gd.mLoadInfo->field_0x20)
        return 0;
    if (near < 2.0f)
        near = 2.0f;
    if (far < near + 2.0f)
        far = near + 2.0f;
    ESimsCam *camera = _gd.GetPlayerCamera();
    if (camera) {
        EVec3 listener;
        EVec3 direction;
        GetListenerPosAndDir(camera, listener, direction);
        int va, vb, vc, vd;
        if (CalculateSurroundVol(listener, direction, position, near, far, va, vb, vc, vd)) {
            heard = 1;
            cXPerson *player = _globals.mPlayerPerson;
            int partner = 0;
            if (player)
                partner = player->GetPersonData(0x15);
            if (partner && partner != person && player->GetID() != person) {
                a += (int)(va * g_social_duck);
                b += (int)(vb * g_social_duck);
                c += (int)(vc * g_social_duck);
                d += (int)(vd * g_social_duck);
            } else {
                a += va;
                b += vb;
                c += vc;
                d += vd;
            }
        }
    }
    if (b > 0x400)
        b = 0x400;
    if (a > 0x400)
        a = 0x400;
    return heard;
}
