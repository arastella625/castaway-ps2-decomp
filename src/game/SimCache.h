#ifndef GAME_SIMCACHE_H
#define GAME_SIMCACHE_H

// Wii: SimCache, the neighbourhood's cache of Sim models (game/unity on Wii); Neighborhood::
// GetSimCache returns it. Only what decompiled code calls is declared.
class SimCache {
public:
    // SequenceManager::StartSequence calls it where the Wii calls ForceFillSimCache.
    void ForceFillSimCache(); // 0x33F5C0
};

// Wii: CachedSimRenderManager (game/unity on Wii), which draws the cached Sims during a
// sequence; SequenceManager holds one at +0x20. Only the calls StartSequence makes are here,
// each at the Wii's place in it.
class CachedSimRenderManager {
public:
    void AddAllCachedSimsForRendering(); // 0x3501F0
    void TurnOffAllSims();               // 0x3502A8
};

#endif
