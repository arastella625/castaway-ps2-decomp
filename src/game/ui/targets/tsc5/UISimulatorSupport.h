#ifndef GAME_UI_TARGETS_TSC5_UISIMULATORSUPPORT_H
#define GAME_UI_TARGETS_TSC5_UISIMULATORSUPPORT_H

#include "common/EGlobal.h"
#include "common/types.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core/UIDialog.h"

class ObjectDefinition;

// Wii: the free functions of namespace UISimulatorSupport that the catalog entries use. The Wii
// keeps the small ones as functions; PS2 inlines them, so their bodies are here.
class IBaseSimInstance;
class cXObject;
template <class T> class TNodeList;

namespace UISimulatorSupport {

// Plays a UI sound through UIAUDIO's instance, made on first use; 1 when it had one.
int play_sound(u32 sound); // 0x2E90C0
int GetObjectValue(class cXObject *object); // 0x2E8C28, Wii's names, all three
void NotifyInventoryOfObjectDeletion(class cXObject *object); // 0x2E8DA0
void CreateGrabObjectMenu(TNodeList<class IBaseSimInstance *> &objects); // 0x2DBD78
bool IsG2DSpawned(); // 0x2E8BD8, name ours: asks _globals.mG2D when there is one
int get_price(class ObjSelector *selector); // 0x2E8AE0  Wii's name
bool ClearActionMenu();        // 0x2E92C8, returns 0 or 1 (PCTTarget::exit_build_buy)
void set_interactor_to_null(); // 0x2E8CD0 (PCTTarget::exit_build_buy)

// Wii: FireMarshall, the fire code's limits and warnings while a screen places things
// (KFTTarget +0x2EC, PCTTarget +0x254). The fire value runs from 0 to 1 and is the larger of how
// full the object memory is and the mean of the wall and fence meters. The Wii's flags are
// bytes; field names are ours.
class FireMarshall {
public:
    int mWarned80;    // 0x00  the value has been over 0.8
    int mWarned95;    // 0x04  and over 0.95
    int mLaunch80;    // 0x08  LaunchWarnings has the 0.8 dialog to show
    int mLaunch95;    // 0x0c  the 0.95 one; AllowPlacement sets it when it refuses
    int field_0x10;   // 0x10  the first dialog LaunchWarnings looks for
    int mOver95Again; // 0x14  over 0.95 after both warnings: EnforceFireCode acts on it
    int mDialogOpen;  // 0x18
    UIDialog mDialog; // 0x1c

    FireMarshall();            // 0x2DBF38
    void EnforceFireCode();    // 0x2E9480
    void LaunchWarnings();     // 0x2E94E8
    // The fire value; with the argument set the object memory is polled first and the walls and
    // fences count too.
    static float GetCompositeFireValue(bool a); // 0x2E9578
    // False, and the 0.95 warning is due, when the value has reached 1.
    bool AllowPlacement();     // 0x2E9648
    void UpdateFireCode();     // 0x2E9780
    void SpawnFirecodeDialog(char *text); // 0x2DC100
    // Wii's names for the two the dialog's functors call.
    void DialogSelectionCallback(int selection); // 0x2E98B0
    void DialogClosedCallback();                 // 0x2E98B8

    // Wii's name; inlined on PS2. How full the object memory is, or 0.97 when it is full and
    // the enable_build_past_fire_code cheat is on.
    static float GetObjectFireValue(bool poll);

    static float m_SavedWallValue;  // 0x499D68
    static float m_SavedFenceValue; // 0x499D6C
};

// The red motive icons' shader IDs, by catalog rating (MODTarget::SetWarning).
extern u32 RedMotiveShaderIDs[]; // 0x4D2B90

// Wii: SelectorFilterFunctor, which catalog entries a shop lists. The Wii's two bools at 6 and 7
// are words at 8 and 0xC here. The field names are ours: the plaza stores set the category
// mask (1 bakery, 2 toy store, 4 emporium, 8 smoothie, 0x10 ice cream, 0x20 coffee), the shop
// level and an 8 at 4.
struct SelectorFilterFunctor {
    s16 mCategories; // 0x00
    s16 mShopLevel;  // 0x02  -1 for any
    s16 field_0x4;   // 0x04
    s16 pad_0x6;     // 0x06
    int field_0x8;   // 0x08
    int field_0xc;   // 0x0c

    SelectorFilterFunctor();
};

inline s16 *get_definition(ObjSelector *selector)
{
    return selector ? selector->GetDefinition() : 0;
}

// The selector's catalog name copied into name, or an empty string; 1 when there was one.
inline int get_name(ObjSelector *selector, u16 *name)
{
    if (name == 0 || selector == 0)
        return 0;
    ObjSelector *master = selector->GetMasterSelector();
    if (master == 0)
        return 0;
    ELocString string = master->GetSelectorCatalogName();
    const u16 *characters = string;
    if (characters)
        ewcscpy(name, characters);
    else
        *name = 0;
    return characters != 0;
}

inline int get_desc(ObjSelector *selector, u16 *desc)
{
    if (desc == 0 || selector == 0)
        return 0;
    ObjSelector *master = selector->GetMasterSelector();
    if (master == 0)
        return 0;
    ELocString string = master->GetSelectorCatalogDescription();
    const u16 *characters = string;
    if (characters)
        ewcscpy(desc, characters);
    else
        *desc = 0;
    return 1;
}

bool IsSkillCatalogRating(int rating);              // 0x2E8B20
bool IsPlazaShopObject(u16 type, u16 category);    // 0x2E8B60
bool IsPlazaShopCategory(u16 category);            // 0x2E8B98
bool SelectedSimIsPet();                           // 0x2E8BA8
int GetSimoleonsPerPetPoint();                     // 0x2E8C08, 5
float GetPlazaSellBackRate();                      // 0x2E8C10, a half

// Fills values and kinds from the selector's catalog ratings, at most count of them.
int get_motives(ObjSelector *selector, u32 count, int *values, int *kinds); // 0x2DB830
int GetObjSelector3dDisplayInfo(ObjSelector *selector, ObjectDefinition *definition); // 0x2DBA90

}

// "<COLOR_FFFF0000>-missing-name-" and "-missing-description-" as 16-bit characters: what a
// catalog entry shows when its token has no string. The names are ours.
extern const u16 gCatalogMissingName[];        // 0x4D2DD0
extern const u16 gCatalogMissingDescription[]; // 0x4D2E10

#endif
