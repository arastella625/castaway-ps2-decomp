#ifndef ENGINE_GRAPHICS_EINSTANCE_H
#define ENGINE_GRAPHICS_EINSTANCE_H

// Wii: EInstance, the base of the things the renderer draws. Only the type enum is declared
// so far; its value names are ours, from the subclass that returns each.
class EInstance {
public:
    enum InstType {
        INST_TYPE_FLOOR = 2 // EIFloor::GetInstName
    };
};

#endif
