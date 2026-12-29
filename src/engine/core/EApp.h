#ifndef ENGINE_CORE_EAPP_H
#define ENGINE_CORE_EAPP_H

#pragma interface

#include "common/types.h"
#include "base/ngc/EThread.h"

class EAHeap;
class EString;
class ERMovie;

// Wii: OVERALL_GAME_STATE, what the game is doing (front end, in a level and so on). Only the
// type is needed here, for the setters' mangled names.
enum OVERALL_GAME_STATE {
    OVERALL_GAME_STATE_NONE = 0
};

// Wii: EApp, the application thread. PS2 vtable 0x4FF5D8: the constructor (0x3E3F00) and
// destructor (0x3E3F68) store it at 0x20, after EThread's fields. The PS2 table has one slot
// more than the Wii's, slot 6 before GetRootDirectory; it returns the "-mp" path SetupPaths
// stores at 0x154, so it is called GetMediaPath here (our name). From 0x134 on, each field is
// the Wii's offset less 0x314, from the Wii constructor, PlayMovie and the state setters.
class EApp : public EThread {
public:
    int field_0x24;                // 0x24  Wii 0x33C (a byte there), cleared by the constructor
    int field_0x28;                // 0x28
    int mArgCount;                 // 0x2C
    const char **mArgs;            // 0x30  the command line's, the program's name first
    char mCommandLine[0x134 - 0x34]; // 0x34  Wii 0x348: the arguments in one line. Name ours
    int mMoviePlaying;             // 0x134 Wii 0x448: IsMoviePlaying tests for 1 or 2
    int mMovieStarting;            // 0x138 Wii 0x44C: PlayMovie sets 1, StopMovie clears it
    ERMovie *mMovie;               // 0x13C Wii 0x450
    u32 mMovieId;                  // 0x140 Wii 0x454: PlayMovie's first argument
    int mMovieArg1;                // 0x144 Wii 0x458
    int mMovieArg2;                // 0x148 Wii 0x45C
    OVERALL_GAME_STATE mGameState; // 0x14C Wii 0x460
    OVERALL_GAME_STATE mMenuOwner; // 0x150 Wii 0x464
    const char *mMediaPath;        // 0x154 PS2 only: "p:" unless "-mp" is given
    EString *mRootDirectory;       // 0x158 Wii 0x468: "-rp", or "/"

    EApp(); // 0x3E3F00

    virtual ~EApp();                                       // 0x3E3F68
    virtual void Main();                                   // 0x3E27F8
    virtual void SetupPaths();                             // 0x3E3F98
    virtual void SetupForMovie();                          // 0x3E4080
    virtual void CleanupAfterMovie();                      // 0x3E4088
    virtual const char *GetMediaPath();                    // 0x3E3E40
    virtual const char *GetRootDirectory();                // 0x3E3E48
    virtual const char *GetBuildVersion();                 // 0x3E3E58
    virtual const char *GetAppName();                      // 0x3E3E68
    virtual int GetPrefetchBlockSize();                    // 0x3E3E78
    virtual int GetScratchBuffSize();                      // 0x3E3E80
    virtual void PlayMovie(u32 movie, int arg1, int arg2); // 0x3E4090
    virtual void StopMovie();                              // 0x3E40B0
    virtual bool IsMovieStarting();                        // 0x3E40B8
    virtual bool IsMoviePlaying();                         // 0x3E40C8
    virtual EAHeap *GetMovieHeap();                        // 0x3E40D8
    virtual int GetEventTableSize();                       // 0x3E3E88
    virtual void SetGameState(OVERALL_GAME_STATE state);   // 0x3E3E90
    virtual void SetMenuOwner(OVERALL_GAME_STATE owner);   // 0x3E3E98
    virtual void ShowInitialDisplay();                     // 0x3E3EA0
    virtual void Init();                                   // 0x3E3EA8
    virtual void Update();                                 // 0x3E3EB0
    virtual void PostFrameUpdate();                        // 0x3E3EB8
    virtual void UpdateAfterHotSync();                     // 0x3E3EC0
    virtual void SystemInit();                             // 0x3E4058
    virtual void SystemUpdate();                           // 0x3E2940
    virtual int GetAppStackSize();                         // 0x3E3EC8
    virtual void Shutdown();                               // 0x3E3ED0

    inline void SetArgs(int count, char **args); // Wii's name; in EPS2Main.cpp
    // Wii: the text after an argument's name in the command line, or 0.
    const char *GetArg(const char *name) const; // 0x3E40F8
};

// Wii: _pApp, the one application object.
extern EApp *_pApp; // 0x49FDB0

// Wii: EORDbgTrace, the engine's debug print; empty in the release build.
void EORDbgTrace(const char *format, ...); // 0x3D7090

#endif
