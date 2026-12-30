#ifndef GAME_SIMULATOR_CORE2_BEHAVIORFINDER_H
#define GAME_SIMULATOR_CORE2_BEHAVIORFINDER_H

class Behavior;
class ReconBuffer;

// Wii: BehaviorFinder, ObjectFolder's base there; only its first function is known here.
class BehaviorFinder {
public:
    virtual void ReconBehavior(Behavior **behavior, ReconBuffer *buffer, int version); // 0
};

#endif
