#include "game/simulator/core2/HitMan.h"
#include "engine/resource/ERSoundEvent.h"

// Wii: cTrack, one playing sound. Its event's flags say how it ends and what its arguments are.

// 0x1DB838. Wii: OnEndPlaying. Sends register 0x11 when the event asks for it; true unless the
// event's bit 23 keeps the track.
int cTrack::OnEndPlaying()
{
    if (mEvent->field_0x18_b & 1)
        SetRegister(0x11, 0);
    if (mEvent->field_0x16_c)
        return 0;
    return 1;
}

// 0x1DBD30. Wii: SetVolume.
int cTrack::SetVolume(int volume)
{
    return SetRegister(9, volume);
}

// 0x1DBD50. Wii: SetPan.
int cTrack::SetPan(int pan)
{
    return SetRegister(10, pan);
}

// 0x1DBD70. Wii: UpdateVolPan. Passes the current volume and the pan to the channel.
int cTrack::UpdateVolPan()
{
    if (mChannel) {
        mChannel->SetVolume(CalculateCurrentVolume());
        mChannel->SetPan(mPan);
    }
    return 1;
}

// 0x1DBDC0 and 0x1DBDD0. Wii: GetMinRange and GetMaxRange.
u8 cTrack::GetMinRange()
{
    return mEvent->field_0x1b;
}

u8 cTrack::GetMaxRange()
{
    return mEvent->field_0x1c;
}

// 0x1DBDF8. Wii: GetArgsType.
int cTrack::GetArgsType()
{
    return mEvent->field_0x16_b;
}