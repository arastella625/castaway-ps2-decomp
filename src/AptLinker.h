#ifndef APTLINKER_H
#define APTLINKER_H

#include "EAStringC.h"

// Wii: AptLinker, which connects loaded movies to the clips they were loaded into.
class AptLinker {
public:
    ~AptLinker(); // 0x363AE0

    void Update(); // 0x3981F0
    // Wii: loads a movie into the clip named target; no movie unloads what is there.
    void Load(const EAStringC &movie, EAStringC target); // 0x399198
};

extern AptLinker *gpLinker; // 0x529944

#endif
