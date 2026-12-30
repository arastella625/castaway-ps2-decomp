#include "game/ui/targets/tsc5/UISimulatorSupport.h"
#include "base/core/EContainerStream.h"
#include "engine/graphics/ERShader.h"
#include "game/ISimInstance.h"
#include "game/ui/targets/tsc5/ActionMenuInline.h"
#include "game/ui/targets/tsc5/ActionMenu.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/GameData.h"
#include "game/interactor/BlueprintInteractor.h"
#include "game/interactor/InteractorManager.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/UIAUDIO.h"
#include "base/core/ewcs.h"
#include "game/interactor/GrabManipulator.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/GoalUnlock.h"
#include "game/simulator/core/InventoryItems.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/targets/tsc5/UISimulatorSupportInline.h"
#include "game/ui/targets/s2c/G2DTarget.h"

// Wii's names. A Sim's name, else the object's; and its icon, with the shader through the pointer.
const u16 *GetObjectMenuName(cXObject *object);          // 0x3495D8
u32 GetShaderForObject(cXObject *object, ERShader **shader); // 0x3260E8

// GetFamily gives a Family, but the two calls below reach slot 51, one past Family's own:
// PlayerFamilyImpl adds it (0x4B6FA0 has SetStatValue there). Name ours.
class PlayerFamily : public Family {
public:
    virtual int SetStatValue(int index, s16 value); // 51
};

inline IGoalUnlock *GetGoals()
{
    return (IGoalUnlock *)GetNeighborhood()->GetGoalAndUnlockData();
}

// Catalog ratings 7 to 13 are skills; 0 to 6 and 14 to 17 are not. Anything outside 0 to 17
// counts as a skill.
inline bool IsSkillCatalogRatingInline(int rating)
{
    switch (rating) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        return false;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        return true;
    case 14:
    case 15:
    case 16:
    case 17:
        return false;
    }
    return true;
}

bool UISimulatorSupport::IsSkillCatalogRating(int rating)
{
    return IsSkillCatalogRatingInline(rating);
}

inline bool IsPlazaShopObjectInline(u16 type, u16 category)
{
    if (type != 8)
        return false;
    return UISimulatorSupport::IsPlazaShopCategory(category);
}

// Object type 8 with one of the six plaza shop category bits.
bool UISimulatorSupport::IsPlazaShopObject(u16 type, u16 category)
{
    if (type != 8)
        return false;
    return IsPlazaShopCategory(category);
}

bool UISimulatorSupport::IsPlazaShopCategory(u16 category)
{
    return (category & 0x3f) != 0;
}

bool UISimulatorSupport::SelectedSimIsPet()
{
    cXPerson *person = _globals.mPlayerPerson;
    if (person)
        return person->IsPet();
    return false;
}

int UISimulatorSupport::GetSimoleonsPerPetPoint()
{
    return 5;
}

float UISimulatorSupport::GetPlazaSellBackRate()
{
    return 0.5f;
}

// Wii's body: the second Instance() folds into the first's load.
int UISimulatorSupport::play_sound(u32 sound)
{
    if (UIAUDIO::Instance() == 0)
        return 0;
    UIAUDIO::Instance()->PlaySound(sound);
    return 1;
}

// Leaves blueprint mode first when a build tool (interactor types 3 to 7, and 9) is up.
bool UISimulatorSupport::set_interactor_to_null()
{
    InteractorModule::InteractorManager *manager = InteractorModule::InteractorManager::GetSingleton();
    int type = manager->GetPlayerInteractorType(0);
    switch (type) {
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9: {
        InteractorModule::BlueprintInteractor *interactor =
            (InteractorModule::BlueprintInteractor *)manager->GetPlayerInteractor(0, type);
        if (InteractorModule::BlueprintInteractor::m_blueprintMode)
            interactor->ExitBlueprintMode();
        break;
    }
    }
    return InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractorToNull(0);
}

bool UISimulatorSupport::ClearActionMenu()
{
    if (_gd.mHud && ((H2DTarget *)_gd.mHud)->mActionMenu) {
        ((H2DTarget *)_gd.mHud)->mActionMenu->CloseMenuInline(false);
        return true;
    }
    return false;
}

void UISimulatorSupport::MakeCatalogMoneyString(u16 *text, int amount, bool colour)
{
    if (colour) {
        ewcscpy(text, gCatalogColourTag);
        text += ewcslen(gCatalogColourTag);
    }
    UIObjectBase::makeMoneyString(amount, text, true);
}

void UISimulatorSupport::MakeCatalogPriceMoneyString(u16 *text, int amount, bool colour)
{
    if (colour)
        ewcscpy(text, gCatalogColourTag);
    else
        ewcscpy(text, (const u16 *)"\0");
    ewcscat(text, _globals.GetPDAString("label_price"));
    u16 *end = (u16 *)(ewcslen(text) * 2 + (u32)text);
    if (colour) {
        ewcscpy(end, gCatalogColourTag);
        end += ewcslen(gCatalogColourTag);
    }
    UIObjectBase::makeMoneyString(amount, end, true);
    ConvertSpacesToUnderscores(text);
}

void UISimulatorSupport::MakeCatalogPricePetpointString(u16 *text, int amount, bool colour)
{
    if (colour)
        ewcscpy(text, gCatalogColourTag);
    else
        ewcscpy(text, (const u16 *)"\0");
    ewcscat(text, _globals.GetPDAString("label_price"));
    UIObjectBase::makePetPointString(amount, text + ewcslen(text), true);
    ConvertSpacesToUnderscores(text);
}

void UISimulatorSupport::ConvertSpacesToUnderscores(u16 *text)
{
    int length = ewcslen(text);
    for (int i = 0; i < length; i++) {
        if (text[i] == ' ')
            text[i] = '_';
    }
}

int UISimulatorSupport::get_name(ObjSelector *selector, u16 *name)
{
    return get_nameInline(selector, name);
}

int UISimulatorSupport::get_desc(ObjSelector *selector, u16 *desc)
{
    return get_descInline(selector, desc);
}

ObjSelector *UISimulatorSupport::get_obj_selector(int guid)
{
    ObjectFolder *folder = GetObjectFolder();
    ObjSelector *selector;
    if (folder)
        selector = folder->GetSelectorByGUID(guid);
    else
        selector = 0;
    return selector;
}

s16 *UISimulatorSupport::get_definition(ObjSelector *selector)
{
    return get_definitionInline(selector);
}

// Not matched: 3 of 16 words. The null test of the master selector is the other way round
// (bnel and the load here, beql and the zero in our build). Tried: the definition through the
// inline, a conditional expression both ways, if/else and a zero set first.
#ifdef NON_MATCHING
int UISimulatorSupport::get_price(ObjSelector *selector)
{
    if (selector) {
        s16 *definition = get_definitionInline(selector->GetMasterSelector());
        if (definition)
            return definition[0x12];
    }
    return 0;
}
#endif

static inline int GetObjectValueInline(cXObject *object)
{
    if (object == 0)
        return 0;
    int value = object->GetCurrentValue();
    if (object->GetSelector() == 0)
        return value;
    ObjSelector *master = object->GetSelector()->GetMasterSelector();
    if (master == 0)
        return value;
    s16 *definition = master->GetDefinition();
    if (definition && IsPlazaShopObjectInline(definition[0x45], definition[0x28]))
        value = (int)(value * 0.5f);
    return value;
}

int UISimulatorSupport::GetObjectValue(cXObject *object)
{
    return GetObjectValueInline(object);
}

void UISimulatorSupport::DeleteObjectInHand()
{
    InteractorModule::GrabManipulator *hand =
        (InteractorModule::GrabManipulator *)InteractorModule::InteractorManager::GetSingleton()
            ->GetPlayerInteractor(0, 3);
    if (hand)
        hand->DestroyObjectInHand((InteractorModule::GrabManipulator::eDestroyObjectContext)1);
}

void UISimulatorSupport::NotifyInventoryOfObjectDeletion(cXObject *object)
{
    if (object) {
        InventoryItems *inventory = GetInventoryFromCurrentFamily();
        if (inventory)
            inventory->NotifyItemDestroyed(object);
    }
}

void UISimulatorSupport::RecordPetPointsSpent(s16 points)
{
    PlayerFamily *family = (PlayerFamily *)GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
    int total = family->GetStatValue(21) + points;
    family->SetStatValue(21, total);
}

InventoryItems *UISimulatorSupport::GetInventoryFromCurrentFamily()
{
    InventoryItems *inventory = 0;
    if (_globals.mPlayerPerson)
        inventory = _globals.mPlayerPerson->mNeighbor->GetFamily()->GetInventory();
    return inventory;
}

// Not matched: 2 of 31 words, the register of the definition (v1 in the game, v0 here). The
// search is the one UICatalogItemObject::Initialize inlines, which matches. Tried: early return,
// if/else, a conditional expression, and locals for the definition and the result.
#ifdef NON_MATCHING
UISimulatorSupport::ObjectResData *UISimulatorSupport::GetResDataFromSelector(ObjSelector *selector)
{
    ObjSelector *found = FindSelectorContainingResData(selector);
    return found ? GetResData(found->GetDefinition()) : 0;
}
#endif

// Not matched: 6 of 42 words. The game keeps the selector in the argument's register and loads
// its folder in a branch-likely slot. Tried: the selector in a local (assigned before and inside
// the test), nested ifs, one combined test, and the icon by a conditional expression.
#ifdef NON_MATCHING
u32 UISimulatorSupport::GetObjectIconFromObject(cXObject *object)
{
    if (object == 0 || object->GetSelector() == 0)
        return 0;
    return GetObjectIconFromSelector(object->GetSelector());
}
#endif

void UISimulatorSupport::CreateObjectFolderSelectorArray(ObjSelector ***selectors, u32 *count)
{
    ObjSelector **array = 0;
    u32 size = 0;
    u32 i = 0;
    ObjectFolder *folder = GetObjectFolder();
    if (folder) {
        size = folder->CountSelectors();
        array = new ObjSelector *[size];
        ObjSelector *selector = 0;
        ObjSelector **next = array;
        while ((selector = folder->GetNextSelector(selector)) != 0 && i < size) {
            *next++ = selector;
            i++;
        }
    }
    *count = size;
    *selectors = array;
}

// Not matched: 1 of 52 words. The test of the 0x20 item limit is a beql in the game and a beqz
// here, with the same delay slot. Tried: one combined test, separate tests, the count compared
// directly, and the result in a bool.
#ifdef NON_MATCHING
// An object that is in the inventory's own list (the definition's +0x88) is put back there;
// anything else becomes an object item. The hand is emptied either way.
bool UISimulatorSupport::PlaceObjectInHandToCurrentFamilyInventory()
{
    InteractorModule::GrabManipulator *hand =
        (InteractorModule::GrabManipulator *)InteractorModule::InteractorManager::GetSingleton()
            ->GetPlayerInteractor(0, 3);
    if (!hand)
        return false;
    InventoryItems *inventory = GetInventoryFromCurrentFamily();
    if (inventory == 0)
        return false;
    if (!inventory->CanHoldMoreNonTokens())
        return false;
    cXObject *object = hand->GetPlacementObject()->GetObjectInHand();
    if (object == 0 || object->GetSelector() == 0)
        return false;
    if (object->GetSelector()->GetDefinition()[0x44])
        inventory->AddOwnableItem(object);
    else
        inventory->AddObjectItem(object);
    hand->DestroyObjectInHand((InteractorModule::GrabManipulator::eDestroyObjectContext)3);
    return true;
}
#endif

bool UISimulatorSupport::IsBookUnlocked(int book)
{
    return GetGoals()->IsUnlocked(book, -1, -1);
}

bool UISimulatorSupport::IsPageUnlocked(int book, int page)
{
    return GetGoals()->IsUnlocked(book, page, -1);
}

int UISimulatorSupport::GetGoalState(int book, int page, int goal)
{
    IGoalUnlock *goals = GetGoals();
    return goals->IsUsed(book, page, goal) ? goals->IsCompleted(book, page, goal) : -1;
}

int UISimulatorSupport::IsMotiveUnlocked(int motive)
{
    return GetGoals()->IsMotiveUnlocked(motive);
}

bool UISimulatorSupport::IsDeathImminentOrNoSim()
{
    bool result = false;
    if (_globals.mPlayerPerson == 0)
        result = _gd.mAuthorMode == 0;
    else if (_globals.mPlayerPerson->mMotives.mMotives[7] <= -98.0f)
        result = true;
    return result;
}

bool UISimulatorSupport::IsG2DSpawned()
{
    return _globals.mG2D ? _globals.mG2D->IsG2DSpawned() : false;
}

// What a catalog entry's 3D picture needs: the four words its callers pass to Install3DObject.
// False without a model.
int UISimulatorSupport::GetObjSelector3dDisplayInfo(ObjSelector *selector, ObjectDefinition *definition)
{
    if (definition == 0)
        return 0;
    if (selector == 0)
        return 0;
    ObjSelector *found = FindSelectorContainingResData(selector);
    if (found == 0)
        return 0;
    ObjectResData *data = GetResData(found->GetDefinition());
    if (data->CountAnims() == 0)
        return 0;
    ObjectAnimDef *anim = data->GetFirstAnim();
    u32 *info = (u32 *)definition;
    info[1] = anim->mModelID;
    info[0] = data->field_0x20;
    info[2] = anim->mAnimationID;
    info[3] = 0;
    return info[1] != 0;
}

namespace InteractorModule {
void RecomputeLightingGrid(cXObject *object); // 0x178470, empty
}

int UISimulatorSupport::SellObjectInHand()
{
    InteractorModule::GrabManipulator *hand =
        (InteractorModule::GrabManipulator *)InteractorModule::InteractorManager::GetSingleton()
            ->GetPlayerInteractor(0, 3);
    if (hand) {
        cXObject *object = hand->GetPlacementObject()->GetObjectInHand();
        if (object) {
            play_sound(0x590D3A50);
            if (!_globals.mEnableFreeItems)
                SetSimulatorFunds(GetSimulatorFunds() + GetObjectValueInline(object));
            bool light = object->GetData(0x10) == 1;
            hand->DestroyObjectInHand((InteractorModule::GrabManipulator::eDestroyObjectContext)2);
            if (light)
                InteractorModule::RecomputeLightingGrid(0);
            FireMarshall::GetCompositeFireValue(true);
        }
    }
}

typedef eastl::multimap<int, int, eastl::greater<int>, eastl::allocator> RatingMap;

// The game's copy is out of line, at 0x2C1308.
template <>
eastl::rbtree_iterator<RatingMap::value_type, const RatingMap::value_type *, const RatingMap::value_type &>::
rbtree_iterator(const RatingMap::iterator &other);

// The catalog ratings from the best down: the first `count` of them, with what each is of. A
// skill the object teaches at all counts as 99.
int UISimulatorSupport::get_motives(ObjSelector *selector, u32 count, int *values, int *kinds)
{
    if (selector == 0)
        return 0;
    ObjSelector *master = selector->GetMasterSelector();
    if (master == 0)
        return 0;
    RatingMap ratings;
    u32 i;
    for (i = 0; i < 18; i++) {
        int rating = master->GetCatalogRating(i);
        if (i == 16)
            rating = 0;
        if (IsSkillCatalogRatingInline(i) && rating)
            rating = 99;
        ratings.insert(eastl::pair<const int, int>(rating, i));
    }
    RatingMap::const_iterator it = ratings.begin();
    for (i = 0; i < count; i++) {
        kinds[i] = (*it).second;
        values[i] = (*it).first;
        ++it;
    }
    return 1;
}

void UISimulatorSupport::CreateFilteredObjectFolderSelectorArray(ObjSelector ***selectors, u32 *count,
                                                                 ObjSelector **all, u32 allCount,
                                                                 SelectorFilterFunctor *filter)
{
    int allowed = 0;
    u32 i;
    int n = 0;
    i = 0;
    if (allCount) {
        do {
            allowed += filter->ObjectAllowed(all[i]);
        } while (++i < allCount);
    }
    if (allowed == 0) {
        *count = 0;
        *selectors = 0;
        return;
    }
    ObjSelector **result = new ObjSelector *[allowed];
    for (i = 0; i < allCount; i++) {
        if (filter->ObjectAllowed(all[i]))
            result[n++] = all[i];
    }
    *count = allowed;
    *selectors = result;
}

// The menu for picking one of several objects at the cursor, each by its name.
int UISimulatorSupport::CreateGrabObjectMenu(TNodeList<ISimInstance *> &objects)
{
    if (objects.Head() == 0) {
    none:
        return 0;
    }
    if (_gd.mHud == 0)
        goto none;
    ActionMenu *menu = ((H2DTarget *)_gd.mHud)->mActionMenu;
    if (menu == 0)
        goto none;
    menu->CloseMenuInline(false);
    BString2 name;
    ERShader *shader = 0;
    for (NLIteratorPtrType *node = objects.Head(); node; node = node->mNext) {
        cXObject *object = ((ISimInstance *)node->mValue)->mObject;
        name = GetObjectMenuName(object);
        u32 icon = GetShaderForObject(object, &shader);
        menu->AddMenuItem(object, 0, name, icon, shader, false);
        if (shader) {
            shader->DelRef();
            shader = 0;
        }
    }
    menu->ShowMenu(false);
    return 1;
}
