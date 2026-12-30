#ifndef GAME_GAMEEFFECTSMANAGER_H
#define GAME_GAMEEFFECTSMANAGER_H

#include "engine/effects/EffectsManager.h"

class ELevelDrawData;
struct EOrderTableData;

// Wii: EffectsPreRenderVisitor, which puts each visible effect in the level's draw order. PS2
// vtable 0x4DA2E8. Its destructor (0x34A148) and the two other Visits (0x34A178 and 0x34A180,
// which return true) are inline functions of the original, not written here.
class EffectsPreRenderVisitor : public Effects::EffectsVisitor {
public:
    virtual ~EffectsPreRenderVisitor();
    virtual bool Visit(Effects::Effect &effect);
    virtual bool Visit(Effects::FastParticleEmitter &emitter); // 0x328DD8
    virtual bool Visit(Effects::EffectsSequencer &sequencer);

    static u8 s_DaveRemoveTheSuck[]; // 0x514CB0  Wii's name: the owner of every entry
};

// Wii: GameEffectsManager, no fields on either build.
class GameEffectsManager {
public:
    static GameEffectsManager *s_pSingleton; // 0x49AD80  Wii's name

    GameEffectsManager() {}
    static GameEffectsManager *GetSingleton(); // 0x34A188
    void PreRender() const;                    // 0x34A1C8
    static void RenderCB(ELevelDrawData &data, EOrderTableData *entry); // 0x34A210
};

#endif
