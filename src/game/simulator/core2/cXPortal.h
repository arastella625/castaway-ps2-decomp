#ifndef GAME_SIMULATOR_CORE2_CXPORTAL_H
#define GAME_SIMULATOR_CORE2_CXPORTAL_H

// The vtable (0x4B71C0, which the constructor stores) stays external.
#pragma interface

#include "game/simulator/core/cXMTObject.h"

class ObjectModule;
class ObjSelector;

// Wii: cXPortal, a door or other portal object: a multi-tile object of type 8 (ConstructObject
// makes one for that type, 0x16C bytes). Only what the decompiled code calls is declared.
class cXPortal : public cXMTObject {
public:
    // Each route's score through this portal, by route ID less one; 10001 is one not planned yet.
    eastl::vector<f32, eastl::allocator> mRouteScores; // 0x15c  name ours

    cXPortal(ObjSelector *selector, cXMTObject *leader, ObjectModule *module); // 0x1DE5D0
    static void FailedPortalTree(ObjectModule *module, cXObject *object, cXPortal *portal);
    static int InitPortalRoute(ObjectModule *module, cXObject *object, cXObject *dest);        // 0x1DE7A0
    static cXPortal *FindBestPortal(ObjectModule *module, cXObject *object, cXObject *dest);   // 0x1B60C0
    static void BeginningPortalTree(ObjectModule *module, cXObject *object, cXPortal *portal); // 0x1B6808
    static s16 FindAvailRouteID(ObjectModule *module);                   // 0x1B57D8  Wii's name
    static void ClearRoute(ObjectModule *module, s16 route, f32 score);  // 0x1DE828  Wii's name
    // Wii's name, inlined on PS2.
    void SetRouteScore(s16 route, f32 score)
    {
        while (mRouteScores.size() < route)
            mRouteScores.push_back(10001.0f);
        mRouteScores[route - 1] = score;
    }
    // Wii's name, inlined on PS2. No score for a route the portal hasn't seen.
    f32 GetRouteScore(s16 route)
    {
        if (route > 0) {
            u16 index = route;
            if (mRouteScores.size() >= index)
                return mRouteScores[route - 1];
        }
        return 0.0f;
    }
    f32 GetDistToPortal(cXPortal *portal);                          // 0x1B58F8  Wii's name
    cXPortal *GetOtherSide();                                       // 0x1B5578
    static void ClearRouteScores(ObjectModule *module, s16 route); // 0x1B5EF8
    virtual ~cXPortal(); // 0x1DE618
    static void DirtyAllRoutes(ObjectModule *module); // 0x1DE718
    void ApplyWallStyle(bool a); // 0x1B4F68  Wii's name
    // Saves older than version 0x34 get their wall style again.
    virtual void PostLoad(int version, Globs::TransitionType type); // 0x1DE970
    virtual int CanPlace(const FTilePt &tile, int level, cXObject *object, int slot); // 0x1B5138
    virtual void Place(const FTilePt &tile, int level, cXObject *object, int slot); // 0x1DE6D0
    virtual void Pickup();                                             // 0x1B53E8
    virtual void Initialize();                                         // 0x1DE6A8
    virtual void ReconStream(ReconBuffer *buffer, int a, bool b);      // 0x1B5628
    virtual u32 ReconType();                                           // 0x1DE708  'DOOR'
};

#endif
