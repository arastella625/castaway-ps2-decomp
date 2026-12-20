#include "engine/effects/EffectsManager.h"

namespace Effects {

// Wii: l_bIsInitialized, a file static there; declared here so the rebuild links it by address.
extern int l_bIsInitialized; // 0x49FE00

bool InitializeEffectsSystem()
{
    if (!l_bIsInitialized) {
        l_bIsInitialized = 1;
        InitEffectsMath();
        FastParticleEmitter::InitModule();
        return EffectsManager::GetSingleton()->Initialize();
    }
    return false;
}

bool ShutdownEffectsSystem()
{
    if (l_bIsInitialized) {
        l_bIsInitialized = 0;
        EffectsManager::GetSingleton()->Shutdown();
        return true;
    }
    return false;
}

EffectsManager *EffectsManager::GetSingleton()
{
    if (!s_pSingleton)
        s_pSingleton = new EffectsManager;
    return s_pSingleton;
}

bool EffectsManager::Initialize()
{
    if (mInitialized)
        return false;
    mInitialized = 1;
    return true;
}

bool EffectsManager::Shutdown()
{
    return true;
}

bool EffectsManager::DeleteAll()
{
    NLIteratorPtrType *position = mEffects.Head();
    while (position) {
        EffectEntry *entry = EntryList::GetValue(position);
        NLIteratorPtrType *next = position->mNext;
        RemoveEntryFromList(entry, mEffects, &position);
        ScheduleEffectForDeletion(entry);
        position = next;
    }
    return true;
}

bool EffectsManager::DeleteEffect(Effect &effect)
{
    if (!mInitialized)
        return false;
    NLIteratorPtrType *position;
    EffectEntry *entry = FindEffectInList(&effect, mEffects, &position);
    if (entry) {
        RemoveEntryFromList(entry, mEffects, &position);
        ScheduleEffectForDeletion(entry);
    }
    return true;
}

void EffectsManager::ScheduleEffectForDeletion(EffectEntry *entry)
{
    if (!entry->mScheduled) {
        entry->mScheduled = 1;
        AddEntryToList(entry, mPendingDeletes);
    }
}

// The entry and the effect are both freed when it can't be listed.
bool EffectsManager::AddEffect(Effect *effect)
{
    EffectEntry *entry = new EffectEntry(effect);
    bool added = AddEntryToList(entry, mEffects);
    if (!added) {
        delete effect;
        delete entry;
    }
    return added;
}

bool EffectsManager::AddEntryToList(EffectEntry *entry, EntryList &list)
{
    if (!entry)
        return false;
    list.AddTail(entry);
    return true;
}

bool EffectsManager::RemoveEntryFromList(EffectEntry *entry, EntryList &list, NLIteratorPtrType **position)
{
    // One condition: both failures share the return block placed right after the test.
    NLIteratorPtrType *node;
    if (!entry || !(node = position ? *position : list.Search(entry)))
        return false;
    list.Remove(node);
    return true;
}

EffectsManager::EffectEntry *EffectsManager::FindEffectInList(Effect *effect, EntryList &list,
                                                                NLIteratorPtrType **position)
{
    for (NLIteratorPtrType *node = list.Head(); node; node = node->mNext) {
        EffectEntry *entry = EntryList::GetValue(node);
        if (entry->mEffect == effect) {
            if (position)
                *position = node;
            return entry;
        }
    }
    return 0;
}

bool EffectsManager::ForEachActiveEffect(EffectsVisitor &visitor)
{
    return ForEachEffectInList(visitor, mEffects);
}

// Stops at the first effect whose Accept returns false.
bool EffectsManager::ForEachEffectInList(EffectsVisitor &visitor, EntryList &list)
{
    for (NLIteratorPtrType *node = list.Head(); node; node = node->mNext) {
        if (!EntryList::GetValue(node)->mEffect->Accept(visitor))
            return false;
    }
    return true;
}


// Wii: makes an emitter (from the caller's parameters when it gives them) and runs it, or
// deletes it again when the emitter resource does not set it up.
Effect *EffectsManager::CreateEffect(REffectsEmitter &emitter, Effect::ClientParams *params)
{
    if (!mInitialized)
        return 0;
    FastParticleEmitter *effect;
    if (params)
        effect = new FastParticleEmitter(*params);
    else
        effect = new FastParticleEmitter;
    if (!effect->Init(emitter)) {
        delete effect;
        return 0;
    }
    AddEffect(effect);
    return effect;
}

// Wii: the emitter starts with nothing to draw.
FastParticleEmitter::FastParticleEmitter()
{
    field_0x16c = 0;
    field_0x190 = 0;
    field_0x194 = 0;
    field_0x198 = 0;
    field_0x19c = 0;
    field_0x19e = 0;
    field_0x1a0 = 0;
    field_0x1a4 = 0;
    field_0x1a8 = 0;
}

FastParticleEmitter::FastParticleEmitter(const Effect::ClientParams &params) : Effect(params)
{
    field_0x16c = 0;
    field_0x190 = 0;
    field_0x194 = 0;
    field_0x198 = 0;
    field_0x19c = 0;
    field_0x19e = 0;
    field_0x1a0 = 0;
    field_0x1a4 = 0;
    field_0x1a8 = 0;
}

} // namespace Effects
