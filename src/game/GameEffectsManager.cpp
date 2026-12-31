#include "game/GameEffectsManager.h"
#include "engine/core/EEngine.h"
#include "game/level/ELevelDrawData.h"
#include "game/level/EOrderTableData.h"
#include "game/level/ERLevel.h"

GameEffectsManager *GameEffectsManager::GetSingleton()
{
    if (!s_pSingleton)
        s_pSingleton = new GameEffectsManager;
    return s_pSingleton;
}

bool EffectsPreRenderVisitor::Visit(Effects::FastParticleEmitter &emitter)
{
    if (!(emitter.mFlags & 0x800))
        return true;

    EOrderTableData entry;
    entry.SetDefaults();
    const Effects::Effect::ClientParams &params = emitter.mParams;
    entry.mPlayer = (int)&emitter;
    if (params.field_0x4c || !params.field_0x44)
        entry.mPos = (const EVec3 *)emitter.mCombined.m[3];
    else
        entry.mPos = (const EVec3 *)params.field_0x44;
    entry.field_0x8[0] = params.field_0x40;
    entry.mOwner = s_DaveRemoveTheSuck;
    entry.mCallback = GameEffectsManager::RenderCB;

    ERLevel *level = _pEngine->GetCurrentLevel();
    if (!level)
        return false;
    if (params.field_0x48) {
        entry.field_0x4 = 0x8000;
        level->InsertInDOFForegroundObjectList(entry);
    } else {
        level->InsertInOrderTable(entry);
    }
    return true;
}

void GameEffectsManager::PreRender() const
{
    EffectsPreRenderVisitor visitor;
    Effects::EffectsManager::GetSingleton()->ForEachActiveEffect(visitor);
}

void GameEffectsManager::RenderCB(ELevelDrawData &data, EOrderTableData *entry)
{
    Effects::Effect *effect = (Effects::Effect *)entry->mPlayer;
    if (effect) {
        effect->Render(data.mRC);
        data.DirtyShader();
    }
}
