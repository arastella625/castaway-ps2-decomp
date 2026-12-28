#include "game/simulator/core/CTGMicroTimer.h"
#include "game/simulator/objectdata/XObjLang.h"

extern "C" int rand();

// The date and time packed in a word, minutes and seconds lowest. 0 when the clock can't be read.
u32 GetTimeDate(); // 0x19B630

// Wii: StubObject::MakeNewGUID, an unused GUID for a character made in the game.
class StubObject {
public:
    static int MakeNewGUID(); // 0x1E27A0
};

int StubObject::MakeNewGUID()
{
    int guid;
    do {
        long count;
        QueryPerformanceCounter(&count);
        guid = GetTimeDate();
        guid ^= (int)count ^ rand();
    } while (GetObjectFolder()->GuidAlreadyExists(guid));
    GetObjectFolder()->AddNewGuid(guid);
    return guid;
}
