// EGlobal's members and the free helpers beside them in the Wii's game/unity. The class is
// declared in common/EGlobal.h.
#include "common/EGlobal.h"
#include "game/ui/targets/s2c/G2DTarget.h"
#include "game/ui/core/UITables.h"
#include "game/ui/core/UIButtonImages.h"
#include "game/ui/core/UIScreenManager.h"
#include "game/ui/core/UIRouter.h"
#include "game/ui/core/UIQDTarget.h"
#include "game/ui/core/UIDBTarget.h"
#include "game/ui/core/UIAnalog.h"
#include "game/ui/core/UIAUDIOTarget.h"
#include "game/ui/core/UIAMBIENT.h"
#include "game/ui/core/UI2D.h"
#include "game/simulator/core/SyncAudio.h"
#include "game/simulator/core/EdithDialogPrimitive.h"
#include "game/UIDB.h"
#include "game/AptViewer.h"
#include "engine/manager/EShaderManager.h"
#include "engine/graphics/ERShader.h"
#include "engine/manager/EFontManager.h"
#include "engine/graphics/ERFont.h"
#include "base/core/ENodeList.h"
#include "common/ERQuickdata.h"
#include "game/QuickdataTable.h"
#include "game/level/LevelData.h"
#include "common/StringFunctions.h"
#include "common/Vector.h"
#include "engine/manager/EDatasetManager.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core2/ResFileData.h"
#include "game/NewUIStrings.h"
#include "base/core/engine/dependencies/EAHeap.h"
#include "common/EVec2.h"
#include "common/EVec3.h"
#include "engine/graphics/E3DWindow.h"
#include "engine/graphics/EGraphics.h"
#include "engine/resource/EResourceLoader.h"
#include "game/CameraDirector.h"
#include "game/EHouse.h"
#include "game/EIFloor.h"
#include "game/ESimsApp.h"
#include "game/GameData.h"
#include "game/ISimInstance.h"
#include "game/PlumbBob.h"
#include "game/animation/AwarenessManager.h"
#include "game/animation/SAnimator2.h"
#include "game/interactor/CameraManager.h"
#include "game/interactor/Interactor.h"
#include "game/simulator/core/Family.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/ObjectIterator.h"
#include "game/simulator/core/ObjectModule.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/ui/core/OptionsRecon.h"
#include "game/ui/targets/s2c/H2DTarget.h"
#include "game/ECheats.h"
#include "game/interactor/InteractorManager.h"
#include "game/cas/CasUtils.h"
#include "game/ui/core/UIAUDIO.h"
#include "game/ui/targets/cas/CASTargetTSC6.h"

// The quickdata rows these lookups read, named after the Wii's templates (GetRow<HouseData>
// and so on). Only the fields read here are known.
struct HouseData {
    ELocString mName;    // 0x00
    u8 pad_0x4[0x20];    // 0x04
    u32 mLevelId;        // 0x24
    u32 mGrassShaderId;  // 0x28
};

struct PDAStrings {
    ELocString mText; // 0x00
};

struct MemCardStrings {
    ELocString mText; // 0x00
};

// Wii: GenderStrings, a row per "GS<nn>" name with two texts; GetGenderString returns the
// first when its flag is set. Which gender each is was not checked.
struct GenderStrings {
    ELocString field_0x0; // 0x00
    ELocString field_0x4; // 0x04
};

// The C library's character classes (0x509428), as its isdigit macro reads them: bit 2 is a
// digit. The game indexes with the signed character.
extern "C" const char _ctype_[];
#define CTYPE_ISDIGIT(c) ((_ctype_ + 1)[(int)(c)] & 4)

STATIC_ASSERT(RelationshipTable, sizeof(RelationshipTable) == 0x18);

void EGlobal::SetCam(ESimsCam *cam)
{
    mCam = cam;
}

ESimsCam *EGlobal::GetCam()
{
    return mCam;
}

void EGlobal::SetCameraDirector(CameraDirector *director)
{
    field_0x190 = director;
}

inline E3DWindow *EGlobal::GetWinInline()
{
    if (mCam)
        return mCam->GetWin();
    return 0;
}

E3DWindow *EGlobal::GetWin()
{
    return GetWinInline();
}

void EGlobal::TransformToWorld(const EVec2 &screen, EVec3 &world)
{
    if (GetWinInline())
        GetWinInline()->TransformToWorld(screen, world);
}

ELocString EGlobal::HouseNameText(const char *name)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("HouseData");
    const HouseData *row = (const HouseData *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return _emptyString;
    return row->mName;
}

u32 EGlobal::GetHouseLevelId(const char *name)
{
    if (name == 0)
        return 0;
    const ERQTable *table = mGameQuickdata->GetTable("HouseData");
    const HouseData *row = (const HouseData *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return 0;
    return row->mLevelId;
}

u32 EGlobal::GetHouseGrassShaderId(const char *name)
{
    if (name == 0)
        return 0;
    const ERQTable *table = mGameQuickdata->GetTable("HouseData");
    const HouseData *row = (const HouseData *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return 0;
    return row->mGrassShaderId;
}

// The table comes through GetTableOut; with a plain GetTable the game's reload of
// table->rows was 6 words off (parked rounds 4 to 6).
// BUG: house - 1 == size passes the bounds test and reads past the end.
static inline const Level::LightingSequence *GetHouseLightingSequenceInline(int house)
{
    const ERQTable *table;
    GetTableOut(_globals.mLevelQuickdata, "WorldData", &table);
    if (table->count < 1 || ((const Level::WorldData *)table->rows)->mLevels.size() < house - 1)
        return _globals.GetDefaultLightingSequence();
    return ((const Level::WorldData *)table->rows)->mLevels[house - 1].mLightingSequence;
}

const Level::LightingSequence *EGlobal::GetHouseLightingSequence(int house) const
{
    return GetHouseLightingSequenceInline(house);
}

const Level::LightingSequence *EGlobal::GetCurrentHouseLightingSequence() const
{
    if (mHouse == 0)
        return GetDefaultLightingSequence();
    return GetHouseLightingSequenceInline(mHouse->GetLotNum());
}

const Level::LightingSequence *EGlobal::GetDefaultLightingSequence() const
{
    const ERQTable *table = _globals.mLevelQuickdata->GetTable("LevelLightingSequence");
    if (table != 0)
        return (const Level::LightingSequence *)_globals.mLevelQuickdata->GetRow(table, "Default");
    return 0;
}

// As GetHouseLightingSequence: the table comes through GetTableOut (parked rounds 4 to 6).
const Level::LevelData *EGlobal::GetLevelData(int house) const
{
    const ERQTable *table;
    GetTableOut(_globals.mLevelQuickdata, "WorldData", &table);
    if (table->count < 1 || ((const Level::WorldData *)table->rows)->mLevels.size() < house - 1)
        return 0;
    return &((const Level::WorldData *)table->rows)->mLevels[house - 1];
}

// GetLevelData calling this too is 3 words off, so its body is written out above.
static inline const Level::LevelData *GetLevelDataInline(int house)
{
    const ERQTable *table;
    GetTableOut(_globals.mLevelQuickdata, "WorldData", &table);
    if (table->count < 1 || ((const Level::WorldData *)table->rows)->mLevels.size() < house - 1)
        return 0;
    return &((const Level::WorldData *)table->rows)->mLevels[house - 1];
}

const Level::LevelData *EGlobal::GetCurrentLevelData() const
{
    if (mHouse == 0)
        return 0;
    return GetLevelDataInline(mHouse->GetLotNum());
}

const Level::WorldData *EGlobal::GetWorldData() const
{
    const ERQTable *table = _globals.mLevelQuickdata->GetTable("WorldData");
    if (table->count == 0)
        return 0;
    return (const Level::WorldData *)table->rows;
}

// A row of NewUIStrings, or the text given converted to 16-bit characters.
ELocString EGlobal::GetNewUIString(const char *name, const char *text)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("NewUIStrings");
    const NewUIStrings *row = (const NewUIStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0 && text == 0) {
        row = (const NewUIStrings *)_globals.mGameQuickdata->GetRow(table, "deprecated_string_message");
    } else if (text != 0 && strlen(text) < 0x404) {
        u16 buffer[0x404];
        const u16 *characters = buffer;
        CopyCharStrToWString(text, buffer, sizeof(buffer));
        // BUG: the string returned points into this stack frame.
        ELocString result;
        result.entry = (const ELocEntry *)&characters;
        return result;
    }
    if (row == 0)
        return _emptyString;
    return row->mText;
}

// Wii: WantCategory, a row per want category, and its WantItem list (12 bytes an item: the
// loop steps 0xC). Only the fields GetWantFearCategoryString reads are named.
struct WantItem {
    u16 mId;          // 0x00
    ELocString mText; // 0x04
    u32 field_0x8;    // 0x08
};

struct WantCategory {
    int mId;                 // 0x00
    VECTOR<WantItem> mItems; // 0x04
};

// Searches the categories for the id, then that category's items; _emptyString if either
// is missing.
ELocString EGlobal::GetWantFearCategoryString(int category, int item)
{
    const ERQTable *table;
    GetTableOut(mGameQuickdata, "WantCategory", &table);
    if (table) {
        const WantCategory *rows = (const WantCategory *)table->rows;
        for (int i = 0; i < (int)table->count; i++) {
            if (rows[i].mId == category) {
                const VECTOR<WantItem> &items = rows[i].mItems;
                for (int j = 0; j < items.size(); j++) {
                    if (items[j].mId == item)
                        return items[j].mText;
                }
                break;
            }
        }
    }
    return _emptyString;
}

// Wii: the fallback is GetNewUIString("deprecated_string_message", 0), which PS2 inlines with
// its unused 0x808-byte buffer; the Wii calls isdigit, which PS2 expands.
ELocString EGlobal::GetGenderString(const char *name, bool a)
{
    ELocString fallback = _globals.GetNewUIStringInline("deprecated_string_message", 0);
    if (name == 0 || strncmp("GS", name, 2) != 0 || strlen(name) != 4)
        return fallback;
    if (!CTYPE_ISDIGIT(name[2]) || !CTYPE_ISDIGIT(name[3]))
        return fallback;
    unsigned int number = 0;
    Sscanf(name + 2, "%d", &number);
    if (number >= 100)
        return fallback;
    const ERQTable *table = mGameQuickdata->GetTable("GenderStrings");
    const GenderStrings *row = (const GenderStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row != 0) {
        if (a)
            return row->field_0x0;
        return row->field_0x4;
    }
    return fallback;
}

ELocString EGlobal::GetPDAString(const char *name)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("PDAStrings");
    const PDAStrings *row = (const PDAStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return _emptyString;
    return row->mText;
}

// The table is fetched through GetTableOut, whose out-parameter leaves the game's second
// null test; parked until round 7 for want of it.
const RelationshipTable *EGlobal::GetRelationshipTableRow(u32 id)
{
    if (id == 0)
        return 0;
    const ERQTable *table;
    GetTableOut(mGameQuickdata, "RelationshipTable", &table);
    if (table) {
        const RelationshipTable *rows = (const RelationshipTable *)table->rows;
        for (int i = 0; i < (int)table->count; i++) {
            if (rows[i].mId == id)
                return &rows[i];
        }
    }
    return 0;
}

ELocString EGlobal::GetMemCardString(const char *name)
{
    if (name == 0)
        return _emptyString;
    const ERQTable *table = mGameQuickdata->GetTable("MemCardStrings");
    const MemCardStrings *row = (const MemCardStrings *)_globals.mGameQuickdata->GetRow(table, name);
    if (row == 0)
        return _emptyString;
    return row->mText;
}

// Wii: SpriteIdToResIdNode, a row of the sprite table, sorted by sprite id. 12 bytes.
struct SpriteIdToResIdNode {
    u32 mSpriteId;    // 0x00
    u32 field_0x4;    // 0x04
    u32 field_0x8;    // 0x08
};

// The sprite table's copy of FindRes (core2/ResFileData.h has the template), written as a
// specialization because only this file uses it. The Wii's recursion is a loop on PS2.
template <>
const SpriteIdToResIdNode *FindRes(const SpriteIdToResIdNode *begin, const SpriteIdToResIdNode *end, int id)
{
    // One variable holds the count and then the difference, as the game's a3 does.
    int count = end - begin;
    if (count <= 0)
        return 0;
    if (count == 1) {
        if (begin->mSpriteId == id)
            return begin;
        return 0;
    }
    const SpriteIdToResIdNode *middle = begin + count / 2;
    count = id - middle->mSpriteId;
    if (count == 0)
        return middle;
    if (count > 0)
        return FindRes(middle + 1, end, id);
    return FindRes(begin, middle, id);
}

const SpriteIdToResIdNode *EGlobal::ConvertSpriteIdToResId(u32 spriteId)
{
    const ERQTable *table = mSpriteQuickdata->GetTable("SpriteIdToResIdNode");
    const SpriteIdToResIdNode *rows = (const SpriteIdToResIdNode *)table->rows;
    return FindRes(rows, rows + table->count, spriteId);
}

int GetSimulatorFunds()
{
    if (GetSimulator() == 0)
        return 0;
    return GetSimulator()->GetFunds();
}

bool SetSimulatorFunds(int funds)
{
    if (GetSimulator() == 0)
        return false;
    GetSimulator()->SetFunds(funds);
    return true;
}

int GetSimPetPoints()
{
    return 0;
}

u32 LoadHousePreloadDataset(int lot, char *suffix)
{
    char name[0x40];
    Sprintf(name, "lot_%02d%s", lot, suffix);
    _datasetman.AddRefAsync(name);
    return EResourceManager::CalcId(name, true);
}

// Wii: the three debug cheats author mode turns on, as bytes there.
void EGlobal::SetAuthorModeCheats()
{
    mEnableFreeItems = 1;
    mEnableClothingCatalog = 1;
    field_0x414 = 1;
}

cXPerson *EGlobal::GetSelectedPerson() const
{
    return mPlayerPerson;
}

ELocString EGlobal::GetLiveModeMenuUIString(const char *name) const
{
    return _emptyString;
}

int EGlobal::GetPlayerCheats() const
{
    return mPlayerCheats;
}

bool EGlobal::IsPlayerCheatOn(int cheat) const
{
    // The mask as its own local: written inline, GCC tests (cheats >> cheat) & 1 instead.
    int mask = 1 << cheat;
    return (mPlayerCheats & mask) != 0;
}

// The player's cursor, less the house's origin, as a whole tile. The world's y is the tile's x.
void EGlobal::GetCursorPosAsFtile(FTilePt &tile)
{
    EVec3 pos(0.0f);
    InteractorModule::Interactor *cursor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, -1);
    if (cursor)
        pos = *cursor->GetPosOutOfLine();
    f32 x = pos.x - _globals.field_0x15c;
    f32 y = pos.y - _globals.field_0x160;
    // Rounded half up: both truncated first, then each raised if the rest is a half or more.
    int tileX = (int)y;
    int tileY = (int)x;
    if (y - (f32)tileX >= 0.5f)
        tileX++;
    if (x - (f32)tileY >= 0.5f)
        tileY++;
    tile.Set(tileX, tileY);
}

// Cheat 0x17 only plays a sound. Any other flips its bit; turning on 5 to 8 also gives the
// Create-a-Sim screen a bonus clothing item, unless it is using an archetype, in which case it
// counts as off for the sound.
void EGlobal::TogglePlayerCheat(int cheat)
{
    if (cheat == 0x17) {
        UIAUDIO::Instance()->PlaySound(0x3A8DE294);
        return;
    }
    int mask = 1 << cheat;
    mPlayerCheats ^= mask;
    bool on = IsPlayerCheatOnInline(cheat);
    if (on && (u32)(cheat - 5) < 4) {
        if (_gd.field_0x48 && !CasUtils::UseArchetype())
            _gd.field_0x48->AddBonusClothingItem(cheat);
        else
            on = false;
    }
    if (Globs::pSound) {
        if (on)
            UIAUDIO::Instance()->PlaySound(0xFF0225B4);
        else
            UIAUDIO::Instance()->PlaySound(0x2D93D88C);
    }
}

void EGlobal::SetStartStallTimer()
{
}

void EGlobal::TraceStallTimer(char *label)
{
}

// Wii: ESpriteRender, one sprite's renderer; 0x130 bytes. Only what is read here.
class ESpriteRender {
public:
    int mMarked;       // 0x00  Wii: Mark sets it. Name ours
    u32 pad_0x4[5];
    cXObject *mObject; // 0x18  Wii too
    u8 pad_0x1c[0x114];

    void *operator new(unsigned int size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    ESpriteRender(); // 0x322540
    void Mark() { mMarked = 1; }
};

// Wii: ESpriteRenderMan, the list of them.
class ESpriteRenderMan : public ENodeList {
public:
    ESpriteRender *AddSprite(cXObject *object)
    {
        ESpriteRender *sprite = new ESpriteRender;
        sprite->mObject = object;
        AddTail((u32)sprite);
        return sprite;
    }
    void MarkSprite(cXObject *object)
    {
        for (ENodeListNode *node = mList.mHead; node; node = node->mNext) {
            ESpriteRender *sprite = (ESpriteRender *)node->mData;
            if (sprite->mObject == object)
                sprite->Mark();
        }
    }
};

ESpriteRender *EGlobal::AllocSpriteRenderer(cXObject *object)
{
    return mSpriteRenderMan->AddSprite(object);
}

void EGlobal::FreeSpriteRenderer(cXObject *object)
{
    if (mSpriteRenderMan)
        mSpriteRenderMan->MarkSprite(object);
}

// 8 of 65 words differ: the game saves new's result (move s2, v0) before it loads the first
// character, and starts the loop's pointer after the first test; here the load comes first and
// the registers swap. Logic complete. Tried: the copy assigned apart from its declaration, a
// while, a do-while, the test in the assignment, == 0, a cast, a temporary, a pointer.
#ifdef NON_MATCHING
// A neighbourhood family name that starts with '#' is a key: the rest, up to the first
// character whose low byte is 0 and at most 64 characters, replaces the name. The game keeps a
// byte copy of each character it never reads.
void EGlobal::GetNghFamilyName(BString2 &name) const
{
    if (name.length() && name[0] == '#') {
        int i = 0;
        const u16 *text = name.c_str() + 1;
        u16 *copy = new u16[name.length() + 1];
        char ascii[64];
        for (; i < 64; i++) {
            copy[i] = text[i];
            ascii[i] = text[i];
            if (!ascii[i])
                break;
        }
        name = copy;
        delete[] copy;
    }
}
#endif

int EGlobal::GetWallIndex(const WallTile *tile) const
{
    const VECTOR<WallTile *> &walls = *mWallSet;
    int count = walls.size();
    for (int i = 0; i < count; i++) {
        if (walls[i] == tile)
            return i;
    }
    return 0;
}

void EGlobal::RecalcHouse()
{
    if (mHouse) {
        mHouse->ReCalcHouse();
        mHouse->mObjects->PostLoad();
    }
}

void EGlobal::EndSaveGame() const
{
    if (_globals.mHouse)
        _globals.mHouse->ReCalcHouse();
    SAnimator2::SetWallArrayDirty();
}

// Bits 1 and 2 of the definition's word 0x5B.
static inline int HasZeroExtentOverride(cXObject *object)
{
    return (object->GetDef()[0x5b] & 6) != 0;
}

// 2 of 29 words differ: the first test of the iterator is in v0 in the game, v1 here. Tried: while
// and do loops, a result variable, the test of the pointer itself, with and without the local.
#ifdef NON_MATCHING
int EGlobal::CheckForZeroExtentOverride(const CTilePt &tile, const cXObject *object) const
{
    for (ObjectIterator it(tile, ObjectIterator::kAll); !it.finished(); ++it) {
        cXObject *other = *it;
        if (other != object && HasZeroExtentOverride(other))
            return 1;
    }
    return 0;
}
#endif

int EGlobal::CheckForZeroExtentOverride(const cXObject *object) const
{
    return HasZeroExtentOverride((cXObject *)object);
}

// 1 of 52 words differs: the last argument is copied as it is in the game, so
// FrameBufferClearRequestFlag returns a bool; EGraphics.h declares it u32.
#ifdef NON_MATCHING
void EGlobal::SetBackgroundColor(float r, float g, float b) const
{
    EVec3 color;
    int alpha;
    _pGfx->GetBackgroundColor(color, alpha);
    _pGfx->SetBackgroundColor(EVec3(r, g, b), alpha, _pGfx->FrameBufferClearRequestFlag());
}
#endif

void EGlobal::UseOptionsScreenAdjustXY() const
{
    bool changed = false;
    s8 x = _globals.mOptionsRecon->mScreenXOffset;
    if (x < -25) {
        x = -25;
        changed = true;
    } else if (x > 25) {
        x = 25;
        changed = true;
    }
    s8 y = _globals.mOptionsRecon->mScreenYOffset;
    if (y < -25) {
        y = -25;
        changed = true;
    } else if (y > 25) {
        y = 25;
        changed = true;
    }
    if (changed) {
        _globals.mOptionsRecon->mScreenXOffset = x;
        _globals.mOptionsRecon->mScreenYOffset = y;
    }
    _pGfx->SetScreenXOffset(x);
    _pGfx->SetScreenYOffset(y);
}

bool EGlobal::IsSaveGameEnabled() const
{
    bool enabled = false;
    if (_gd.mHudTarget->GetHUDMode() == 0) {
        if (!_globals.mCameraDirector->IsLockedState() || !_globals.mCameraDirector->GetLetterBox())
            enabled = true;
    }
    return enabled;
}

void EGlobal::AdvanceSelectedPerson()
{
    ObjectModule *module = GetObjectModule();
    if (module == 0 || !module->IsSelectionSwitchingAllowed())
        return;
    cXPerson *person = FindNextSelectablePerson(_globals.mPlayerPerson, false);
    if (person)
        SetSelectedPerson(person);
}

void EGlobal::BeginSaveGame() const
{
    if (_app.IsCallingThread()) {
        _pGfx->Flush();
        _pResLoader->FlushCommandQueue();
    }
    _pGfx->Flush();
    if (_globals.mHouse && _globals.mGameStateId == 1) {
        _globals.mHouse->DestroyWallsInline();
        EIFloor::DestroyFloors();
    }
    SAnimator2::SetWallArrayDirty();
}

// Wii: ESimPerson, whose PlumbBobOwner base is at +0x4F0.
class ESimPersonFront {
public:
    u8 pad_0x0[0x4f0];
};
class ESimPerson : public ESimPersonFront, public PlumbBobOwner {
};

// Simulator global 3 is the selected Sim's object id, neighbourhood variable 4 its neighbour id.
void EGlobal::SetSelectedPerson(cXPerson *person)
{
    if (person == 0) {
        mPlayerPerson = 0;
        GetSimulator()->mGlobals[3] = 0;
    }
    cXPerson *old = mPlayerPerson;
    if (old == person)
        return;
    if (old) {
        old->SetHilite(old->mMiscFlags & 0x1d);
        ((SAnimator2 *)old->mAnimator)->SetPlayerControl(false);
    }
    if (person) {
        mPlayerPerson = person;
        person->SetHilite((person->mMiscFlags & 0x1f) | 2);
        ((SAnimator2 *)person->mAnimator)->SetPlayerControl(true);
        ESimPerson *sim = (ESimPerson *)person->mESimPerson;
        ((ESimPerson *)person->mESimPerson)->GrabPlumbBob(sim);
        ((SAnimator2 *)person->mAnimator)->mAwareness->Reset();
    }
    if (_gd.mHud)
        _gd.mHud->SelectedPersonChanged(person);
    s16 id = mPlayerPerson ? mPlayerPerson->mID : 0;
    GetSimulator()->mGlobals[3] = id;
    if (mPlayerPerson)
        GetNeighborhood()->mVars[4] = mPlayerPerson->mPersonData[12];
    GetSimulator()->mGlobals[3] = id;
}

// Variable 0xB holds the id of the object's first tile; a Sim is one tile, so it is its own.
static inline bool IsLead(cXPerson *person)
{
    s16 id = person->mID;
    return id == person->GetData(0xb);
}

bool EGlobal::SelectPrevInFamily(Family *family, int index)
{
    ObjectModule *module = GetObjectModule();
    int count = family->CountMembers();
    if (index == -1)
        index = count;
    for (int i = index - 1; i >= 0; i--) {
        cXPerson *person = module->GetPersonByGUID(family->GetIndexedMember(i)->mGUID);
        if (person && IsLead(person) && person != mPlayerPerson &&
            !(person->mMiscFlags & 0x40) && person->IsInWorldOutOfLine() && !person->GetData(0x22) &&
            person->IsSelectableByPlayer()) {
            SetSelectedPerson(person);
            return true;
        }
    }
    return false;
}

inline int EGlobal::GetFamilyIndexOfPerson(ObjectModule *module, Family *family,
                                           const cXPerson *person) const
{
    if (person) {
        int count = family->CountMembers();
        for (int i = 0; i < count; i++) {
            if (module->GetPersonByGUID(family->GetIndexedMember(i)->mGUID) == person)
                return i;
        }
    }
    return -1;
}

// The selection steps back through the selected Sim's family, then through the families before
// it, wrapping round; when nobody else can be selected it reselects the same Sim.
void EGlobal::ReverseSelectedPerson()
{
    ObjectModule *module = GetObjectModule();
    if (module == 0 || !module->IsSelectionSwitchingAllowed())
        return;
    cXPerson *person = _globals.mPlayerPerson;
    int numFamilies = GetNeighborhood()->GetNumFamilies();
    int index = -1;
    int family = 0;
    while (family < numFamilies) {
        index = GetFamilyIndexOfPerson(module, GetNeighborhood()->GetFamilyByIndex(family), person);
        if (index >= 0)
            break;
        family++;
    }
    if (index < 0) {
        family = 0;
        index = -1;
    }
    if (SelectPrevInFamily(GetNeighborhood()->GetFamilyByIndex(family), index))
        return;
    for (int i = 1; i < numFamilies + 1; i++) {
        if (SelectPrevInFamily(GetNeighborhood()->GetFamilyByIndex((numFamilies + (family - i)) % numFamilies), -1))
            return;
    }
    SetSelectedPerson(person);
}

inline cXPerson *EGlobal::FindNextInFamily(Family *family, int index, cXPerson *person, bool anywhere)
{
    ObjectModule *module = GetObjectModule();
    int count = family->CountMembers();
    for (int i = index + 1; i < count; i++) {
        cXPerson *next = module->GetPersonByGUID(family->GetIndexedMember(i)->mGUID);
        if (next && IsLead(next) && next != person && !(next->mMiscFlags & 0x40)) {
            if (!anywhere) {
                if (!next->IsSelectableByPlayer())
                    continue;
            } else {
                if (!next->IsSelectableByPlayer() && next->IsInWorldOutOfLine() == 1)
                    continue;
            }
            return next;
        }
    }
    return 0;
}

// The selection steps forward through person's family, then through the families after it,
// wrapping round. Without a person it starts at the first family.
#ifdef NON_MATCHING
// 7 of 231 words differ (dr.ps1 aligns 228): the game stores family = 0 in the delay slot of
// the numFamilies test and sets index = -1 before GetNumFamilies; ours moves both. The game
// sets family inside `if (person)` as the Wii does, but written that way family loses its
// stack slot (197 aligned). Tried: family initialised at its declaration in four orders,
// assigned in each branch, a for loop, no else branch; the helper's single `return next`
// with continues is what brought the rest in.
cXPerson *EGlobal::FindNextSelectablePerson(cXPerson *person, bool anywhere)
{
    ObjectModule *module = GetObjectModule();
    if (module == 0 || !module->IsSelectionSwitchingAllowed())
        return 0;
    int numFamilies = GetNeighborhood()->GetNumFamilies();
    int index = -1;
    int family = 0;
    if (person) {
        while (family < numFamilies) {
            index = GetFamilyIndexOfPerson(module, GetNeighborhood()->GetFamilyByIndex(family), person);
            if (index >= 0)
                break;
            family++;
        }
        if (index < 0) {
            family = 0;
            index = -1;
        }
    } else {
        family = 0;
        index = -1;
    }
    cXPerson *next = FindNextInFamily(GetNeighborhood()->GetFamilyByIndex(family), index, person, anywhere);
    if (next)
        return next;
    for (int i = 1; i < numFamilies + 1; i++) {
        next = FindNextInFamily(GetNeighborhood()->GetFamilyByIndex((family + i) % numFamilies), -1,
                                person, anywhere);
        if (next)
            return next;
    }
    return 0;
}
#endif

// Wii: deletes the house first and stores 0, so nothing finds the old one while the new one
// is built.
// Wii: CreateAptViewer, a function there.
static inline AptViewer *CreateAptViewer()
{
    _gpAptViewer = new AptViewer;
    return _gpAptViewer;
}

// What the intro movies and the main menu need: the default shader, the font, three quickdata
// tables, the Flash player, the UI's tables and targets, and the shaders the movies share.
void EGlobal::LoadIntroRequirements()
{
    if (!mDefaultShader)
        mDefaultShader = (ERShader *)_shaderman.AddRef(0x1A18CA65, 0, 0);
    if (!mFont) {
        mFont = (ERFont *)_fontman.AddRef(0x67F664FB, 0, 0);
        if (mFont)
            mFont->LoadFont();
    }
    if (!field_0x194)
        field_0x194 = (ERQuickdata *)_quickdataman.AddRef(0xA173A1EE, 0, 0);
    if (!mGameQuickdata)
        mGameQuickdata = (ERQuickdata *)_quickdataman.AddRef(0x37A8CFB9, 0, 0);
    if (!casQuickdata)
        casQuickdata = (ERQuickdata *)_quickdataman.AddRef(0x2A2AF469, 0, 0);
    if (!mOptionsRecon)
        mOptionsRecon = new OptionsRecon;
    LoadPreGlobalRequirements();
    if (!mAptViewer) {
        mAptViewer = CreateAptViewer();
        if (mAptViewer) {
            mAptViewer->Init();
            _globals.mAptViewer->SetUseButtonFilters(false);
            GetVariableCommandTable::Instance();
            SetVariableCommandTable::Instance();
            GetLocalizableCommandTable::Instance();
            UIUpdateTable::Instance();
            UIDrawTable::Instance();
            UI2D::Instance();
            UI3D::Instance();
            UIAUDIO::Instance();
            UIAMBIENT::Instance();
            SyncAudio::Instance();
            UIUserDrawCBTable::Instance();
            UIDB::UIDBInit();
            if (!mRouter)
                mRouter = new UIRouter;
            if (!mQuickdataTarget)
                mQuickdataTarget = new UIQDTarget;
            if (!mDatabaseTarget)
                mDatabaseTarget = new UIDBTarget;
            if (!mAudioTarget)
                mAudioTarget = new UIAUDIOTarget;
            if (!mAnalog)
                mAnalog = new UIAnalog;
            if (!mScreenManager)
                mScreenManager = new UIScreenManager;
            if (!mG2D)
                mG2D = new G2DTarget;
            if (!mEdithDialog)
                mEdithDialog = new EdithDialogPrimitive;
            UIButtonImages::Startup();
            mAptViewer->Load("s2c_root", true);
            SetUIDrawEnable(0);
            SetUIUpdateEnable(0);
            UI2D *ui = UI2D::Instance();
            if (ui) {
                ui->InstallEntry("tile_pane_decor_titleboxcap", 0x0E5C4BEA, "GlobalShaders", 0);
                ui->InstallEntry("tile_fx_tintsquare", 0xAC11814A, "GlobalShaders", 0);
                ui->InstallEntry("ui-tab_back", 0x1CF6E154, "GlobalShaders", 0);
                ui->InstallEntry("ui-tab_front", 0x115F4AFC, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel00_corner", 0xA5B12BED, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel00_side", 0x2FFC53ED, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel00_fill", 0xF93EC6EC, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel01_corner", 0x691B2B73, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel01_side", 0xE4A08048, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel01_fill", 0x32621549, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel02_corner", 0xE7942C90, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel02_side", 0x6234F2E6, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel02_fill", 0xB4F667E7, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel03_corner", 0x2B3E2C0E, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel03_side", 0xA9682143, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel03_fill", 0x7FAAB442, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel04_corner", 0x21FB2517, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel04_side", 0xB46D11FB, "GlobalShaders", 0);
                ui->InstallEntry("tile_pane_bevel04_fill", 0x62AF84FA, "GlobalShaders", 0);
            }
        }
    }
}

// Points the end-of-run cheats at their block and makes the debug cheat lookup.
void EGlobal::LoadPreGlobalRequirements()
{
    Globs::pEORCheats = (EORCheats *)mEORCheats;
    mCheats = new ECheats;
    mCheats->Init(*this);
}

void EGlobal::SetCurHouse(int lot)
{
    delete mHouse;
    mHouse = 0;
    mHouse = new EHouse(EVec2(_globals.field_0x15c, _globals.field_0x160), lot, 0, true, true,
                        true, false);
}

void EGlobal::ClearCurHouse()
{
    delete mHouse;
    mHouse = 0;
}

// The model leaves the level and the house's list before the object forgets it.
void EGlobal::DestroyInstance(IBaseSimInstance **instance)
{
    if (*instance) {
        ISimInstance *model = (ISimInstance *)(*instance)->GetISimInstance();
        if ((cXObject *)mPlayerPerson == model->mObject)
            mPlayerPerson = 0;
        mHouse->GetRLevel()->RemoveInstance(model);
        model->CleanupStuff(mHouse->GetRLevel());
        model->RemoveSubModelsFromHouse(mHouse->GetRLevel());
        mHouse->mObjects->FreeSimsObjectInstance(model);
    }
    *instance = 0;
}

// People get their models elsewhere. An object that already has one is only put in place.
void EGlobal::AllocInstance(cXObject *object)
{
    if (!object->GetSelector()->GetIsPerson()) {
        if (!object->GetISimInstance()) {
            ISimInstance *model = mHouse->mObjects->AddObject(object, mHouse->GetRLevel());
            object->mISimInstance = model ? model->BaseSimInstance() : 0;
        } else {
            ((ISimInstance *)object->GetISimInstance())->BaseSimInstance()->ApplyFlags();
        }
    }
}
