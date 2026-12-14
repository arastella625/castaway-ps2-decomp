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
