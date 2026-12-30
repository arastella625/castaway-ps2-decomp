#ifndef GAME_CAS_CASLISTENER_H
#define GAME_CAS_CASLISTENER_H

#pragma interface

#include "common/types.h"
#include "game/cas/CasEvent.h"

class CasMediator;
class CasSimDescription;
class CasEventChangeFocus;
class CasEventChangeCharacter;
class CasEventInitCharacter;
class CasEventResetCharacter;
class CasEventStoreCharacter;
class CasEventMorphCharacter;
class CasEventResetCharacterDraw;
class CasEventSetMorphRegion;

// Wii: CasListener, what a Create-a-Sim mediator sends its events to. PS2 vtable 0x4AF338, in
// the Wii's slot order: the destructor, HandleEvent, SetMediator, then one handler per event
// type, all empty. One word (the mediator, which SetMediator stores), then the vptr at +4.
// A second base of K2YTarget (at +0x88). The out-of-line destructor is 0x141A78; K2YTarget's
// destructor inlines it, so K2YTarget.cpp defines it inline, as CasEvent's subclasses do with
// ~CasEvent.
class CasListener {
public:
    CasMediator *mMediator; // 0x00  Wii 0x4

    CasMediator *GetMediator() const { return mMediator; } // Wii's name
    CasListener() : mMediator(0) {}
    virtual ~CasListener();                                                  // 0x141A78
    virtual void HandleEvent(const CasEvent &event);                         // 0x124C10
    virtual void SetMediator(CasMediator *mediator);                         // 0x141AA8
    virtual void HandleEventChangeFocus(const CasEventChangeFocus &event);   // 0x141AB0
    virtual void HandleEventChangeCharacter(const CasEventChangeCharacter &event); // 0x141AB8
    virtual void HandleEventInitCharacter(const CasEventInitCharacter &event); // 0x141AC0
    virtual void HandleEventResetCharacter(const CasEventResetCharacter &event); // 0x141AC8
    virtual void HandleEventStoreCharacter(const CasEventStoreCharacter &event); // 0x141AD0
    virtual void HandleEventMorphCharacter(const CasEventMorphCharacter &event); // 0x141AD8
    virtual void HandleEventResetCharacterDraw(const CasEventResetCharacterDraw &event); // 0x141AE0
    virtual void HandleEventSetMorphRegion(const CasEventSetMorphRegion &event); // 0x141AE8
};

#endif
