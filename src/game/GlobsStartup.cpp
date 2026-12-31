#include "base/core/engine/dependencies/EAHeap.h"
#include "game/simulator/core/Inventory.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/Random.h"
#include "weather/WeatherManager.h"

extern LightingParameters sLightingParameters; // 0x5107B8  Wii's name
u32 GetClockCycleCount();                      // 0x34B478  Wii's name
extern "C" void srand(u32 seed);               // 0x47DC08

// Wii has it as a function.
inline cSoundPlayer::cSoundPlayer() : mQueue(eastl::allocator(0))
{
    mInitialized = false;
    mSndSys = 0;
    mEnabled = false;
    mPaused = false;
    mCurrent = 0;
}

inline void *WeatherManager::operator new(unsigned int size)
{
    return MainHeap()->MallocAlignedWrapper(size, 0x10, 0, 0);
}

// Makes the simulator's global objects. Shutdown deletes them.
void Globs::Startup()
{
    pLightingParameters = &sLightingParameters;
    gObjectFolder = new ObjectFolder;
    gObjectFolder->Init("./", true);
    GetIngredientManager();
    pNeighborhood = new Neighborhood;
    pHouse = new House;
    pHouse->Initialize();
    pSound = new cSoundPlayer;
    pSound->Initialize();
    u32 seed = GetClockCycleCount();
    srand(seed);
    SetSRandSeed(seed);
    pWeatherManager = new WeatherManager;
    pWeatherManager->Init();
}
