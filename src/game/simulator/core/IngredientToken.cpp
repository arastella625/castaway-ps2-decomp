#include "game/simulator/core/Inventory.h"

IngredientManager *GetIngredientManager()
{
    return GetIngredientManagerInline();
}

// The "Ingredient" rows' accessors.

u32 IngredientToken::GetLargeShaderSymbol() const
{
    if (mShaders) {
        if (mShaders->mLargeShader)
            return mShaders->mLargeShader;
        if (mShaders->mSmallShader)
            return mShaders->mSmallShader;
    }
    return 0x7515FCF3;
}

u32 IngredientToken::GetSmallShaderSymbol() const
{
    if (mShaders) {
        if (mShaders->mSmallShader)
            return mShaders->mSmallShader;
        if (mShaders->mLargeShader)
            return mShaders->mLargeShader;
    }
    return 0x7515FCF3;
}

int IngredientToken::GetName(ELocString &name) const
{
    if (mShaders) {
        name.entry = mShaders->mName;
        return 1;
    }
    return 0;
}

int IngredientToken::GetDescription(ELocString &desc) const
{
    if (mShaders) {
        desc.entry = mShaders->mDesc;
        return 1;
    }
    return 0;
}

// Without its own strings, a token takes its object's catalog strings.
int InventoryTokens::GetName(ELocString &name) const
{
    if (mShaders) {
        name.entry = mShaders->mName;
        return 1;
    }
    if (mGuid) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGuid);
        if (selector == 0)
            return 0;
        name = selector->GetSelectorCatalogName();
        return 1;
    }
    return 0;
}

int InventoryTokens::GetDescription(ELocString &desc) const
{
    if (mShaders) {
        desc.entry = mShaders->mDesc;
        return 1;
    }
    if (mGuid) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGuid);
        if (selector == 0)
            return 0;
        desc = selector->GetSelectorCatalogDescription();
        return 1;
    }
    return 0;
}

// A food token (flag 4) asked for its own icon skips its row's shaders and goes to its
// object's first: the word at 0x1C of what the definition's word at 0xC0 points to. Only a
// call with `own` set falls back on the row's shaders after that.
u32 InventoryTokens::GetLargeShaderSymbol(bool own) const
{
    if (!own || (int)(mFlags & 4) > 0) {
        if (mShaders) {
            if (mShaders->mLargeShader)
                return mShaders->mLargeShader;
            if (mShaders->mSmallShader)
                return mShaders->mSmallShader;
        }
    }
    if (mGuid) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGuid);
        if (selector && selector->GetDefinition()) {
            const u32 *extra = *(const u32 **)&selector->GetDefinition()[0x60];
            if (extra && extra[7])
                return extra[7];
        }
    }
    if (own == 1) {
        if (mShaders) {
            if (mShaders->mLargeShader)
                return mShaders->mLargeShader;
            if (mShaders->mSmallShader)
                return mShaders->mSmallShader;
        }
    }
    return 0x7515FCF3;
}

u32 InventoryTokens::GetSmallShaderSymbol(bool own) const
{
    if (!own || (int)(mFlags & 4) > 0) {
        if (mShaders) {
            if (mShaders->mSmallShader)
                return mShaders->mSmallShader;
            if (mShaders->mLargeShader)
                return mShaders->mLargeShader;
        }
    }
    if (mGuid) {
        ObjSelector *selector = GetObjectFolder()->GetSelectorByGUID(mGuid);
        if (selector && selector->GetDefinition()) {
            const u32 *extra = *(const u32 **)&selector->GetDefinition()[0x60];
            if (extra && extra[7])
                return extra[7];
        }
    }
    if (own == 1) {
        if (mShaders) {
            if (mShaders->mSmallShader)
                return mShaders->mSmallShader;
            if (mShaders->mLargeShader)
                return mShaders->mLargeShader;
        }
    }
    return 0x7515FCF3;
}

// Wii body: the "IngredientType" table is fetched and dropped; the other two tables' row
// counts are kept.
IngredientManager::IngredientManager()
{
    if (GetObjectFolder()->mDatabase) {
        const ERQTable *types;
        GetTableOf(GetObjectFolder()->mDatabase, "IngredientType", &types);
        const ERQTable *ingredients;
        GetTableOf(GetObjectFolder()->mDatabase, "Ingredient", &ingredients);
        mIngredientCount = ingredients->count;
        const ERQTable *results;
        GetTableOf(GetObjectFolder()->mDatabase, "FoodResult", &results);
        mFoodResultCount = results->count;
    }
}

bool IngredientManager::GetIngredientTypes(const IngredientType **out, u32 max) const
{
    if (out == 0 || max == 0)
        return 0;
    memset(out, 0, max * 4);
    const ERQTable *rows;
    GetTableOf(GetObjectFolder()->mDatabase, "IngredientType", &rows);
    for (u32 i = 0; i < rows->count; i++) {
        if (i >= max)
            break;
        out[i] = &((const IngredientType *)rows->rows)[i];
    }
    return 1;
}

bool IngredientManager::GetIngredientTokens(const IngredientToken **out, u32 max) const
{
    if (out == 0 || max == 0)
        return 0;
    memset(out, 0, max * 4);
    const ERQTable *rows;
    GetTableOf(GetObjectFolder()->mDatabase, "Ingredient", &rows);
    for (u32 i = 0; i < rows->count && i < max; i++)
        out[i] = &((const IngredientToken *)rows->rows)[i];
    return max >= rows->count;
}

const IngredientToken *IngredientManager::FindIngredientToken(s16 id) const
{
    return FindIngredientTokenInline(id);
}

extern "C" void qsort(void *base, unsigned int count, unsigned int size, int (*compare)(const void *, const void *));

// Our names for this one and the next.
int CompareIngredientIDs(const void *a, const void *b)
{
    s16 first = *(const s16 *)a;
    s16 second = *(const s16 *)b;
    if (first == second)
        return 0;
    return first < second ? -1 : 1;
}

struct IngredientSet {
    s16 mIDs[4];

    IngredientSet() { memset(mIDs, 0, sizeof(mIDs)); }
    void Set(s16 a, s16 b, s16 c, s16 d)
    {
        mIDs[1] = mIDs[2] = mIDs[3] = 0;
        mIDs[0] = a;
        s16 first = mIDs[0];
        if (first != b)
            mIDs[1] = b;
        if (first != c && mIDs[1] != c)
            mIDs[2] = c;
        if (mIDs[0] != d && mIDs[1] != d && mIDs[2] != d)
            mIDs[3] = d;
        qsort(mIDs, 4, sizeof(s16), CompareIngredientIDs);
    }
    IngredientSet(const FoodResult *row)
    {
        mIDs[0] = mIDs[1] = mIDs[2] = mIDs[3] = 0;
        if (row) {
            if (row->mIngredients[0])
                mIDs[0] = row->mIngredients[0]->mID;
            if (row->mIngredients[1])
                mIDs[1] = row->mIngredients[1]->mID;
            if (row->mIngredients[2])
                mIDs[2] = row->mIngredients[2]->mID;
            if (row->mIngredients[3])
                mIDs[3] = row->mIngredients[3]->mID;
            qsort(mIDs, 4, sizeof(s16), CompareIngredientIDs);
        }
    }
    bool operator==(const IngredientSet &other) const
    {
        return mIDs[0] == other.mIDs[0] && mIDs[1] == other.mIDs[1] && mIDs[2] == other.mIDs[2]
            && mIDs[3] == other.mIDs[3];
    }
};

const FoodResult *IngredientManager::FindFoodResult(s16 a, s16 b, s16 c, s16 d) const
{
    IngredientSet wanted;
    wanted.Set(a, b, c, d);
    const ERQTable *rows;
    GetTableOf(GetObjectFolder()->mDatabase, "FoodResult", &rows);
    u32 count = rows->count;
    for (u32 i = 0; i < count; i++) {
        const FoodResult *row = &((const FoodResult *)rows->rows)[i];
        IngredientSet set(row);
        if (wanted.mIDs[0] == set.mIDs[0] && wanted.mIDs[1] == set.mIDs[1]
            && wanted.mIDs[2] == set.mIDs[2] && wanted.mIDs[3] == set.mIDs[3])
            return row;
    }
    return 0;
}
