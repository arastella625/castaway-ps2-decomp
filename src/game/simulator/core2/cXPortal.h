#ifndef GAME_SIMULATOR_CORE2_CXPORTAL_H
#define GAME_SIMULATOR_CORE2_CXPORTAL_H

#include "game/simulator/core/cXMTObject.h"

class ObjectModule;
class ObjSelector;

// Wii: cXPortal, a door or other portal object: a multi-tile object of type 8 (ConstructObject
// makes one for that type, 0x16C bytes). Only what the decompiled code calls is declared.
class cXPortal : public cXMTObject {
public:
    u32 pad_0x15c[4]; // 0x15c

    cXPortal(ObjSelector *selector, cXMTObject *leader, ObjectModule *module); // 0x1DE5D0
    static void FailedPortalTree(ObjectModule *module, cXObject *object, cXPortal *portal);
    static int InitPortalRoute(ObjectModule *module, cXObject *object, cXObject *dest);        // 0x1DE7A0
    static cXPortal *FindBestPortal(ObjectModule *module, cXObject *object, cXObject *dest);   // 0x1B60C0
    static void BeginningPortalTree(ObjectModule *module, cXObject *object, cXPortal *portal); // 0x1B6808
    static void DirtyAllRoutes(ObjectModule *module); // 0x1DE718
};

#endif
