#ifndef GAME_SIMULATOR_CORE_AMBIENTSCOREPLAYER_H
#define GAME_SIMULATOR_CORE_AMBIENTSCOREPLAYER_H

#include "common/EVec2.h"
#include "common/EVec3.h"
#include "common/eastl.h"
#include "common/types.h"
#include "engine/manager/EAmbientScoreManager.h"
#include "engine/resource/ERAmbientScore.h"

class AmbientScorePlayer;
class cIGZSnd;

// Wii: timeGetTime, the Windows call's name: milliseconds.
u32 timeGetTime(); // 0x19E280

// Wii: ERAmbientSound, one sound of an ambient score (0x34 bytes). Names ours.
class ERAmbientSound {
public:
    EVec3 mPosition;    // 0x00
    u8 pad_0xc[0xc];
    u8 mVolume;         // 0x18  percent
    u8 mFlags;          // 0x19  1 looping, 2 only in a room
    u8 mPlacement;      // 0x1a  SetInitialSoundPosition switches on it
    u8 mProbability;    // 0x1b  percent, AddSoundBasedOnProbability
    u8 mDistance;       // 0x1c
    u8 mStartHour;      // 0x1d
    u8 mEndHour;        // 0x1e  before the start when the range runs past midnight
    u8 mDirection;      // 0x1f
    u8 mDirectionRange; // 0x20
    u8 mSpeed;          // 0x21
    eastl::vector<u32, eastl::allocator> mSounds; // 0x24  one is picked at random
};

// Wii: AmbientSoundPlayer, one playing sound of the score (0x30 bytes).
class AmbientSoundPlayer {
public:
    AmbientScorePlayer *mScorePlayer; // 0x00
    const ERAmbientSound *mSound;     // 0x04
    cIGZSnd *mPlaying;                // 0x08
    int mVolume;                      // 0x0c  percent, from UpdatePanAndVolume
    int field_0x10;                   // 0x10
    EVec3 mPosition;                  // 0x14
    f32 mVelocityX;                   // 0x20  Wii: an EVec2
    f32 mVelocityY;                   // 0x24
    u32 mSoundID;                     // 0x28
    int mRoom;                        // 0x2c  -1 for none

    AmbientSoundPlayer();  // 0x245820
    ~AmbientSoundPlayer(); // 0x245860
    void SetScorePlayer(AmbientScorePlayer *player);    // 0x2458C8
    void SetAmbientSound(const ERAmbientSound *sound);  // 0x2458D0
    void Update();                // 0x2458D8
    bool Start();                 // 0x1E6DE8
    bool Stop();                  // 0x245908
    bool Pause();                 // 0x245970
    bool UnPause();               // 0x2459A8
    void UpdateSoundPosition();   // 0x2459E0
    void UpdateLoopingSoundPosition(); // 0x1E7A68
    void UpdatePanAndVolume();    // 0x1E7F78
    void UpdateSoundVolume();     // 0x245A40
    const ERAmbientSound *GetAmbientSound() const; // 0x245AD8
    bool IsFinished();            // 0x245AE0
    bool IsValid() const;         // 0x245B30
};

// Wii: AmbientScorePlayer, the lot's background sounds (0x38 bytes, from cBoxX::Init).
class AmbientScorePlayer {
public:
    // Wii: AmbientScorePlayer::ListenerInfo (0x1c bytes), one ear: UpdateListener fills it.
    struct ListenerInfo {
        EVec3 mPosition;  // 0x00
        EVec3 mDirection; // 0x0c
        int mRoom;        // 0x18
    };
    enum State {
        kStopped = 0,
        kPlaying = 1,
        kPaused = 2
    };

    int mState;                    // 0x00
    bool field_0x4;                // 0x04
    ERAmbientScore *mScore;        // 0x08
    AmbientSoundPlayer *mPlayers;  // 0x0c  mPlayerCount of them
    int mActiveCount;              // 0x10
    int mVolume;                   // 0x14  0 to 0x400
    int field_0x18;                // 0x18
    int mPlayerCount;              // 0x1c
    eastl::vector<ListenerInfo, eastl::allocator> mListeners; // 0x20
    f32 mTime;                     // 0x30  the hour
    u32 mLastUpdate;               // 0x34  timeGetTime's

    AmbientScorePlayer();  // 0x244C98
    ~AmbientScorePlayer(); // 0x244D00
    void SetListenerCount(int count); // 0x244D90
    bool Start();          // 0x244E30
    bool Stop();           // 0x244E60
    bool Shutdown();       // 0x244E88
    bool Load(const char *name); // 0x1E67C0
    bool SoundRangeCoversCurTime(const ERAmbientSound *sound) const; // 0x244F48
    bool SoundAlreadyPlaying(const ERAmbientSound *sound);           // 0x245000
    AmbientSoundPlayer *AddSoundBasedOnProbability(
        eastl::vector<const ERAmbientSound *, eastl::allocator> &sounds, int total, bool always); // 0x245090
    int KillAllAmbientSounds();    // 0x245180  an int: Stop turns it into a bool
    AmbientSoundPlayer *AddNewAmbientSoundPlayer(const ERAmbientSound *sound); // 0x245240

    const ERAmbientScore *GetAmbientScore() const { return mScore; }
    int GetVolume() const { return mVolume; }
    void SetVolume(int volume) { mVolume = volume; }
    // Wii: SetPause, inlined on PS2 (cBoxX::PauseAmbient and UnpauseAmbient).
    // BUG: returns at the first player that pauses, so the rest play on.
    bool SetPause(bool pause)
    {
        mState = pause ? kPaused : kPlaying;
        if (!mPlayers)
            return true;
        if (pause) {
            for (int i = 0; i < mPlayerCount; ++i) {
                if (mPlayers[i].IsValid() && mPlayers[i].Pause())
                    return true;
            }
        } else {
            for (int i = 0; i < mPlayerCount; ++i) {
                if (mPlayers[i].IsValid() && mPlayers[i].UnPause())
                    return true;
            }
        }
        return true;
    }
};

#ifdef AMBIENTSCORE_INLINE
// Inline in cBoxX's functions (cBoxX.cpp defines AMBIENTSCORE_INLINE as inline) and out of line
// for other callers (AmbientScorePlayer.cpp defines it as nothing).

// Wii: g_ambientscoreman.
extern EAmbientScoreManager g_ambientscoreman; // 0x584828

// 0x244C98. Wii: AmbientScorePlayer's constructor.
AMBIENTSCORE_INLINE AmbientScorePlayer::AmbientScorePlayer()
    : mState(kStopped), field_0x4(false), mScore(0), mPlayers(0), mActiveCount(0), mVolume(0x400),
      field_0x18(0), mPlayerCount(2),
      mListeners(static_cast<const eastl::allocator &>(eastl::allocator()))
{
    mTime = 0.0f;
    mLastUpdate = timeGetTime();
}

// 0x244D00.
AMBIENTSCORE_INLINE AmbientScorePlayer::~AmbientScorePlayer()
{
    Shutdown();
}

// 0x244E88. Wii: Shutdown. Lets the score go and frees the players.
AMBIENTSCORE_INLINE bool AmbientScorePlayer::Shutdown()
{
    mState = kStopped;
    if (!KillAllAmbientSounds())
        return false;
    KillAllAmbientSounds();
    if (mScore) {
        g_ambientscoreman.DelRef(mScore->field_0x8, (EResourceManager::DelRefMode)1);
        mScore = 0;
    }
    if (mPlayers) {
        delete[] mPlayers;
        mPlayers = 0;
    }
    mActiveCount = 0;
    return true;
}

// 0x244E30. Wii: Start.
AMBIENTSCORE_INLINE bool AmbientScorePlayer::Start()
{
    mLastUpdate = timeGetTime();
    mState = kPlaying;
    return true;
}

#endif

#endif
