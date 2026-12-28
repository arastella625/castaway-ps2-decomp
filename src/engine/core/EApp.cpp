#include "base/core/EFixedString.h"
#include "engine/core/EApp.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EString.h"
#include "engine/core/EAudio.h"
#include "engine/core/EEngine.h"
#include "engine/graphics/EGraphics.h"
#include "engine/manager/EMovieMan.h"
#include "engine/resource/ERMovie.h"

// PS2 only: the "-mp" path from SetupPaths.
const char *EApp::GetMediaPath()
{
    return mMediaPath;
}

const char *EApp::GetRootDirectory()
{
    return mRootDirectory->c_str();
}

const char *EApp::GetBuildVersion()
{
    return "EOR/Maxis Engine v3.0 built 16:04:23 Aug 20 2007 ";
}

// Wii: the base name; the game's app class gives its own.
const char *EApp::GetAppName()
{
    return "Untitled";
}

int EApp::GetPrefetchBlockSize()
{
    return 0;
}

int EApp::GetScratchBuffSize()
{
    return 0;
}

int EApp::GetEventTableSize()
{
    return 8;
}

void EApp::SetGameState(OVERALL_GAME_STATE state)
{
    mGameState = state;
}

void EApp::SetMenuOwner(OVERALL_GAME_STATE owner)
{
    mMenuOwner = owner;
}

void EApp::ShowInitialDisplay()
{
}

void EApp::Init()
{
}

void EApp::Update()
{
}

void EApp::PostFrameUpdate()
{
}

void EApp::UpdateAfterHotSync()
{
}

// The Wii gives 0x20000.
int EApp::GetAppStackSize()
{
    return 0x10000;
}

void EApp::Shutdown()
{
}

// Wii: the constructor ends with a virtual call to SetGameState(0); the PS2 stores the
// field directly.
EApp::EApp()
{
    field_0x24 = 0;
    mMoviePlaying = 0;
    mMovieStarting = 0;
    mMovie = 0;
    mMovieId = 0;
    mRootDirectory = 0;
    EORDbgTrace("\nConstructing application.\n\n");
    _pApp = this;
    mGameState = OVERALL_GAME_STATE_NONE;
}

// Runs the game: starts the engine, updates until something asks to leave, shuts down.
void EApp::Main()
{
    EORDbgTrace("Datatype sizes:\n");
    EORDbgTrace("  sizeof(char)      = %d\n", sizeof(char));
    EORDbgTrace("  sizeof(short)     = %d\n", sizeof(short));
    EORDbgTrace("  sizeof(long)      = %d\n", sizeof(long));
    EORDbgTrace("  sizeof(long long) = %d\n", sizeof(long long));
    EORDbgTrace("  sizeof(int)       = %d\n", sizeof(int));
    EORDbgTrace("  sizeof(float)     = %d\n", sizeof(float));
    // The game prints 4 here: its build makes a double as short as a float (-fshort-double).
    EORDbgTrace("  sizeof(double)    = %d\n", sizeof(float));
    _pApp->SetupPaths();
    if (_pEngine->Init()) {
        SystemInit();
        while (!field_0x24)
            SystemUpdate();
        Shutdown();
        _pEngine->ShutdownThreads(true);
    }
}

// One frame, and the switches into and out of a movie.
void EApp::SystemUpdate()
{
    if (mMoviePlaying == 2 && mMovieStarting != 2) {
        _pGfx->Flush();
        if (mMovie) {
            mMovie->Stop();
            _movieman.DelRef(mMovie, 1);
            mMovie = 0;
        }
        _pEngine->ExitMovieMode();
        CleanupAfterMovie();
    }
    if (mMovieStarting == 1) {
        _pActualAudio->StopMusic();
        SetupForMovie();
        mMovie = (ERMovie *)_movieman.AddRef(mMovieId, 0, 0);
        if (mMovie) {
            _pEngine->EnterMovieMode();
            mMovie->Start(mMovieArg1, mMovieArg2);
            mMovieStarting = 2;
        } else {
            mMovieStarting = 0;
        }
        mMovieId = 0;
    }
    mMoviePlaying = mMovieStarting;
    _pEngine->PreFrameUpdate();
    if (mMovie)
        mMovie->Update();
    Update();
    _pEngine->PostFrameUpdate();
    PostFrameUpdate();
    if (mMovie && mMovie->IsFinished())
        mMovieStarting = 0;
    ValidateAllStacks();
}

EApp::~EApp()
{
    _pApp = 0;
}

// Wii: the media path defaults to "p:" and the root directory to "/"; "-mp" and "-rp" on
// the command line replace them. The root directory's string is made once, from the main
// heap, with no test of the allocation.
void EApp::SetupPaths()
{
    mMediaPath = "p:";
    const char *mediaPath = GetArg("-mp");
    if (mediaPath)
        mMediaPath = mediaPath;
    if (!mRootDirectory) {
        EString *root = (EString *)MainHeap()->MallocWrapper(4, 0);
        root->SetToNull();
        mRootDirectory = root;
    }
    const char *rootPath = GetArg("-rp");
    if (rootPath)
        *mRootDirectory = rootPath;
    else
        *mRootDirectory = "/";
}

void EApp::SystemInit()
{
    Init();
}

void EApp::SetupForMovie()
{
}

void EApp::CleanupAfterMovie()
{
}

void EApp::PlayMovie(u32 movie, int arg1, int arg2)
{
    if (movie) {
        mMovieId = movie;
        mMovieStarting = 1;
        mMovieArg1 = arg1;
        mMovieArg2 = arg2;
    }
}

void EApp::StopMovie()
{
    mMovieStarting = 0;
}

bool EApp::IsMovieStarting()
{
    return mMovieStarting == 1 || mMovieStarting == 2;
}

bool EApp::IsMoviePlaying()
{
    return mMoviePlaying == 1 || mMoviePlaying == 2;
}

EAHeap *EApp::GetMovieHeap()
{
    return MainHeap();
}

const char *EApp::GetArg(const char *name) const
{
    const char *value = 0;
    if (!name) {
        value = mArgs[0];
    } else {
        for (int i = 0; i < mArgCount; i++) {
            TString<0x200> text(mArgs[i]);
            if (text.FindNoCase(name) == 0) {
                int length = strlen(name);
                value = mArgs[i] + length;
                break;
            }
        }
    }
    return value;
}
