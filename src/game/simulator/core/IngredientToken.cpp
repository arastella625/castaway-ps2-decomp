#include "game/simulator/core/Inventory.h"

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
