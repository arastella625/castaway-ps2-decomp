#include "engine/core/EApp.h"
#include "base/core/EFixedString.h"
#include "base/core/EGlobalManager.h"
#include "engine/core/EEngine.h"

// Wii's names.
extern EThread _idleThread;    // 0x57B158  the thread the program started on
extern void (*_pExitFunc)();   // 0x49FDF8  called last of all, when it's set

// Wii's name, inlined on PS2. Keeps the arguments, and all of them as one line; quotes are
// taken out of each argument in place. More than 100 counts as none.
inline void EApp::SetArgs(int count, char **args)
{
    mCommandLine[0] = 0;
    if (count < 0 || count > 100)
        count = 0;
    for (int i = 0; i < count; i++) {
        if (i)
            strcat(mCommandLine, " ");
        strcat(mCommandLine, args[i]);
        TString<0x200> text(args[i]);
        {
            TString<0x200> work;
            text.Remove(work, '"');
        }
        strcpy(args[i], text.mText);
    }
    mArgCount = count;
    mArgs = (const char **)args;
}

// The first half of the Wii's main. Name ours.
int StartUp(int argc, char **argv)
{
    EGlobalManager::Startup();
    _pApp->SetArgs(argc, argv);
    _idleThread.AttachToCallingThread();
    _idleThread.mName = "Idle";
    return 0;
}

// The application gets a thread of its own. The first thread becomes the idle one: it stays in
// EEngine::Idle until the engine shuts down.
int main(int argc, char **argv)
{
    StartUp(argc, argv);
    EApp *app = _pApp;
    app->Create(0x61, app->GetAppStackSize(), 0);
    app->mName = "Application";
    app->Start();
    _idleThread.SetPriority(0x66);
    _pEngine->Idle();
    EGlobalManager::Shutdown();
    if (_pExitFunc)
        _pExitFunc();
    return 0;
}
