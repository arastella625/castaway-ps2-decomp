#ifndef GAME_SIMULATOR_CORE_INVENTORYITEMS_H
#define GAME_SIMULATOR_CORE_INVENTORYITEMS_H

#include "common/eastl.h"
#include "common/types.h"
#include "game/cas/CasSimDescription.h"

namespace Sim {
// Wii: Sim::eDyeColor. Values 1 to 8 (InventoryItems::GetDyeTokenID); the names aren't known.
enum eDyeColor { kDyeColorNone = 0 };
}

class ClothingItem;
class Family;
class ReconBuffer;
class cXObject;
struct InventoryTokens;
struct IngredientToken;

// Wii: InventoryItem. Its vptr comes after the first word. The slots are named from the game's
// ObjectItem, TokenItem and ClothingItem vtables (0x4BB460, 0x4BB570 and 0x4BB230), which
// tools/verify_vtables.py checks. Slot 29 is the destructor: InventoryItems::RemoveItem deletes
// through it.
class InventoryItem {
public:
    s16 mInstanceID; // 0x00  Wii: GetInstanceID, given by InventoryItems::SetInstanceID
    u16 pad_0x2;

    InventoryItem() : mInstanceID(0) {}
    s16 GetInstanceID() const { return mInstanceID; }
    void SetInstanceID(s16 id) { mInstanceID = id; }

    virtual s16 GetID() const;                        // 0: the token's or clothing's ID
    virtual s16 GetCount() const;                     // 1
    virtual u32 GetGuid() const;                      // 2
    virtual s8 GetCategory() const;                   // 3: 0 object, 1 ownable, 2 token, 3 clothing
    virtual s16 GetOwnerID() const;                   // 4
    virtual int GetOwnershipPoints(s16 a) const;      // 5
    virtual int GetNumAttributes() const;             // 6
    virtual s16 GetAttribute(int index);              // 7
    virtual void SetAttribute(int index, s16 value);  // 8
    virtual void AddAtribute(s16 value);              // 9 (the game's spelling)
    virtual s8 GetStatusText();                       // 10
    virtual void SetStatusText(s8 text);              // 11
    virtual void IncrementCount(s16 count);           // 12
    virtual void DecrementCount(s16 count);           // 13
    virtual const InventoryTokens *GetToken();        // 14
    virtual const IngredientToken *GetIngredientToken(); // 15
    virtual void DoStream(ReconBuffer *buffer, int a); // 16
    virtual void LoadItemInfo(cXObject *object, Family *family, s16 a); // 17
    virtual cXObject *MakeObject(Family *family, s16 a); // 18
    virtual bool IsFood();                            // 19
    virtual bool IsFastFood();                        // 20
    virtual bool IsTool();                            // 21
    virtual bool IsFastTool();                        // 22
    virtual bool IsResource();                        // 23
    virtual bool CanBePlanted();                      // 24
    virtual bool IsHandObject();                      // 25
    virtual bool IsClothing();                        // 26
    virtual bool IsDye();                             // 27
    virtual bool IsDyable();                          // 28
    // Inline: the subclasses' destructors store this class's vtable (0x4BCCB8) and nothing else.
    virtual ~InventoryItem() {}                       // 29
    virtual void ClearAttributes();                   // 30
    virtual void SetupOwnershipInfo(cXObject *object); // 31
};

// Wii: InventoryItems. Only what the decompiled code calls is declared so far.
class InventoryItems {
public:
    u8 mNonTokenCount;                                     // 0x00  at most 0x20
    u8 pad_0x1[3];
    eastl::vector<InventoryItem *, eastl::allocator> mItems; // 0x04
    Family *mFamily;                                       // 0x14
    s32 *mCollectedBits;                                   // 0x18
    int mCollectedWords;                                   // 0x1c

    // 0x1F92B8 (the name list's "GetTokenFromID" there is wrong; the Wii constructor has this
    // body): one collected bit for every token ID up to the largest in "InventoryTokens".
    InventoryItems();
    // 0x24DD98: FamilyImpl's destructor calls it on its member with the in-charge flag 2.
    ~InventoryItems();
    void Clear(); // 0x1F9370, Wii's name
    void DoStream(ReconBuffer *buffer, int version); // 0x1FA970
    void SetFamily(Family *family) { mFamily = family; }
    static const struct InventoryTokens *GetTokenFromID(s16 id);
    static InventoryItems *GetTribeInventory();
    // The out-of-line copy of the inline lookup, which the plans and the interpreter call.
    static InventoryItems *GetTribeInventoryOutOfLine(); // 0x24DE38
    // Wii: the tokens that are this tool at this level or better; 0 tokens for no such tool.
    void ResolveToolToToken(s16 tool, s16 level, s16 &first, s16 &last) const; // 0x1FAD28
    // Wii's name. `token` is the best one held; tool 0 is always held.
    int DoesSimHaveTool(s16 tool, s16 level, s16 &token) const; // 0x24E6C8
    inline int IsTokenItemInInventory(s16 id) const;
    static InventoryItems *GetInventoryByNeighborID(s16 id); // 0x24DED8
    int GetTokenItemCount(s16 id) const;                     // 0x24E2C0
    inline int GetTokenItemCountInline(s16 id) const; // its body, in Inventory.h
    void GetChooseableClothingItems(eastl::vector<ClothingItem *, eastl::allocator> &items,
                                    Character::eBodyPart part, bool male, s16 neighborID);
    int GetTokenItemIndex(s16 id);
    // The out-of-line copy of GetTokenItemIndex, which AddItem calls.
    int GetTokenItemIndexOutOfLine(s16 id); // 0x24E200
    bool HasTokenEverBeenCollected(s16 id) const;
    void MarkTokenAsBeingCollected(s16 id);

    ClothingItem *GetClothingItem(s16 neighborID, Character::eBodyPart part);
    // 1 when the item went in (a token merges into the stack it already has), 0 when the
    // inventory is full of other items.
    int AddItem(InventoryItem *item); // 0x1F9470
    static InventoryItems *GetInitialFamilyInventory();
    InventoryItem *GetItemByInstanceID(s16 id);
    void LoadItemInfo(int index, cXObject *object);
    s16 GetDyeTokenID(Sim::eDyeColor color);
    void GetDyesInInventory(s16 *counts); // 0x1FA1F8, one count for each colour
    int AddOwnableItem(cXObject *object);
    int AddObjectItem(int guid);
    int AddObjectItem(cXObject *object);
    void CheckForAddGoals(int guid, s16 token); // 0x1F9AC0
    static s16 GetTokenIDFromGUID(int guid);
    static void RunOnAddTree(Family *family, cXObject *object, s16 index);    // 0x24E658
    static void RunOnRemoveTree(Family *family, cXObject *object, s16 index); // inlined in LoadItemInfo
    static s16 s_nNextInstanceID;

    // Wii: CanHoldMoreNonTokens and SetInstanceID, inlined on PS2.
    bool CanHoldMoreNonTokens() const { return mNonTokenCount < 0x20; }
    static void SetInstanceID(InventoryItem *item)
    {
        if (item && item->GetInstanceID() == 0) {
            item->SetInstanceID(s_nNextInstanceID);
            s_nNextInstanceID++;
        }
    }
    void AddTokenItem(s16 id, s16 count);
    void AddClothingItem(s16 id);
    void RemoveItem(int index, s16 count);
    void PlaceAllItemsOnLot(); // 0x1FA6B8  Wii's name
    void MergeInventories(InventoryItems *other); // 0x1FA4D0
    // Wii keeps these as functions; TryFamilyInventory inlines every one. Inventory.h has them.
    int CountItems();
    // Wii's names: the collection screen's pieces, the tribe's.
    int GetHieroglyphPieceCount();  // 0x1FA0F0
    int GetTreasureMapPieceCount(); // 0x1F9FE8
    u8 GetNonTokenCount() const;
    InventoryItem *GetItem(int index);
    int GetObjectItemIndex(int guid);
    int GetOwnableItemIndex(s16 owner, int guid);
    int GetClothingItemIndex(s16 id);
    int RemoveObjectItem(int guid);
    int RemoveOwnableItem(s16 owner, u32 guid);
    int RemoveTokenItem(s16 id, s16 count);
    // The out-of-line copy, which the design screen calls.
    int RemoveTokenItemOutOfLine(s16 id, s16 count); // 0x24E4B0
    int RemoveClothingItem(s16 id);
    int AddOwnableItem(u32 guid);
    // Wii: AddOwnableItem__14InventoryItemsFi. The out-of-line copy of the body above, which
    // UICatalogItemObject::AddToInventory calls.
    int AddOwnableItem(int guid); // 0x24E0D8
    // The out-of-line copies of two of the bodies above.
    int RemoveObjectItemOutOfLine(int guid);             // 0x24E400
    // 0 when no item has that instance ID.
    int RemoveItemByInstanceID(s16 id, s16 count);       // 0x24E5D8
    int NotifyItemDestroyed(cXObject *object);           // 0x24E650, always 0
    void GetAllClothingItems(eastl::vector<ClothingItem *, eastl::allocator> &items); // 0x24E858
    // Wii's name: puts the item on that Sim; 0 when it could not.
    int PutOnClothingItem(s16 neighborID, ClothingItem *item); // 0x1FAF88
    // Wii's functions, inlined on PS2 (cXObjectClothing.cpp).
    inline ClothingItem *GetClothingItemInline(s16 neighborID, Character::eBodyPart part);
    inline ClothingItem *GetChoosableClothingItemByID(s16 id, s16 neighborID, bool male);
    inline s16 GetClothingCount(s16 id);
    inline void RepairAllClothingItemsToFull();
    inline void RepairClothingItem(s16 neighborID, Character::eBodyPart part);
    inline s32 IsClothingDamaged(s16 neighborID, Character::eBodyPart part);
    static const struct ClothingItemsRow *GetClothingItemsRow(s16 id);
    // The out-of-line copies of the two inline lookups (0x24DF50, 0x24DFE8) by second names.
    static const struct InventoryTokens *GetTokenFromIDOutOfLine(s16 id);
    static const struct ClothingItemsRow *GetClothingItemsRowOutOfLine(s16 id);
    void GimmeAllFood(s16 count);
    void GimmeAllResources(s16 count);
    void GimmeAllTools();         // 0x1FB090
    void Replenish(s16 amount);   // 0x1FB218
    static void GiveBasicItems(); // 0x1FB320
};

#endif
