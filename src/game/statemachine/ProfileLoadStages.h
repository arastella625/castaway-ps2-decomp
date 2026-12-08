#ifndef GAME_STATEMACHINE_PROFILELOADSTAGES_H
#define GAME_STATEMACHINE_PROFILELOADSTAGES_H

// Wii: the load-time profiler. Every function is empty in both builds; the PS2 copies sit at
// 0x270278-0x270298 in the Wii's order (Init, Tick, Done, Log, LoadingScreenStart).
void ProfileLoadStages_Init();
void ProfileLoadStages_Tick(int stage);
void ProfileLoadStages_Done();
void ProfileLoadStages_Log();
void ProfileLoadStages_LoadingScreenStart(unsigned int id);

#endif
