#ifndef GAME_CAS_CASMEDIATORINLINE_H
#define GAME_CAS_CASMEDIATORINLINE_H

#include "game/cas/CasListener.h"
#include "game/cas/CasMediator.h"
#include "game/cas/CasSimRenderer.h"
#include "game/cas/CasSimState.h"

// Wii: PostEvent. PS2 has it out of line (CasMediator.cpp) and inlined into the senders.
inline void CasMediator::PostEventInline(const CasEvent &event) const
{
    event.Log();
    for (CasListener *const *it = mListeners.mpBegin; it != mListeners.mpEnd; ++it)
        (*it)->HandleEvent(event);
}

// The Sim being edited, or null. Also out of line (0x142EE8).
inline CasSimDescription *CasMediator::GetEditSimDescriptionInline()
{
    return mEditSimState ? mEditSimState->GetSimDescription() : 0;
}

// Wii: a function, inlined on PS2 (the scenes' DrawRoom).
inline void CasMediator::DrawSim(ERC *erc)
{
    if (mSimRenderer)
        mSimRenderer->Draw(erc);
}

#endif
