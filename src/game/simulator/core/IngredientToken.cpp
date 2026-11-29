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
