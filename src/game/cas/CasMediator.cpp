#include "game/cas/CasMediatorInline.h"

#include "game/UIDB.h"
#include "game/cas/CasScene.h"
#include "game/cas/CasSimState.h"

CasMediator::CasMediator()
    : mListeners(eastl::allocator("EASTL vector")), mEditSimState(0), mSimRenderer(0), mScene(0),
      mNavTarget(0), mCAFTarget(0), mCasMode(0)
{
    mListeners.resize(0);
    mControllerFilterIds[0] = 0;
    mControllerFilterIds[1] = 0;
}

// Adds a listener once and tells it who its mediator is.
void CasMediator::AddListener(CasListener *listener)
{
    if (listener) {
        bool found = false;
        for (CasListener **it = mListeners.begin(); it != mListeners.end(); ++it) {
            if (*it == listener) {
                found = true;
                break;
            }
        }
        if (!found) {
            listener->SetMediator(this);
            mListeners.push_back(listener);
        }
    }
}

void CasMediator::RemoveListener(CasListener *listener)
{
    if (listener) {
        for (CasListener **it = mListeners.begin(); it != mListeners.end(); ++it) {
            if (*it == listener) {
                (*it)->SetMediator(0);
                mListeners.erase(it);
                break;
            }
        }
    }
}

// Logs the event, then hands it to every listener in the order they were added.
void CasMediator::PostEvent(const CasEvent &event) const
{
    PostEventInline(event);
}

void CasMediator::SetControllerFilterId(u32 id, u32 index)
{
    if (index < 2)
        mControllerFilterIds[index] = id;
}

void CasMediator::SetCasMode(int mode)
{
    mCasMode = mode;
    UIDB::UIDBSetInt("CAS_mode", mode);
}

// The mediator keeps a reference to its scene.
void CasMediator::SetScene(CasScene *scene)
{
    if (mScene)
        mScene->Release();
    mScene = scene;
    if (scene)
        scene->AddRef();
}

CasSimDescription *CasMediator::GetEditSimDescription()
{
    return mEditSimState ? mEditSimState->GetSimDescription() : 0;
}

void CasMediator::RemoveAllListeners()
{
    for (CasListener **it = mListeners.begin(); it != mListeners.end(); ++it)
        (*it)->SetMediator(0);
    mListeners.resize(0);
}

CasMediator::~CasMediator()
{
    RemoveAllListeners();
    if (mScene) {
        mScene->Release();
        mScene = 0;
    }
}
