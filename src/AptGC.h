#ifndef APTGC_H
#define APTGC_H

class AptValue;

// Wii: AptGC, the garbage collector: marks what the rooted values and the globals reach, then
// deletes the other values of the GC pool.
class AptGC {
public:
    static void Initialize();       // 0x395A50
    static void CleanUnreachable(); // 0x395A98
    static void CleanAll();         // 0x395CA0

    // What AptValue::sReferenceRegistrationCb is while marking.
    static void sReferenceRegistrationCb(const AptValue *owner, AptValue *value, const char *name); // 0x395A58
};

#endif
