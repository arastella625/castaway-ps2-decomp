#include "engine/utility/EKeyboard.h"

#pragma implementation "engine/utility/EKeyboard.h"

bool EKeyboard::GetKeyboardState()
{
    return mHeld;
}

bool EKeyboard::HoldKeyboard()
{
    if (mHeld)
        return false;
    mHeld = true;
    return true;
}

bool EKeyboard::ReleaseKeyboard()
{
    if (!mHeld)
        return false;
    mHeld = false;
    return true;
}

EKeyboard::EKeyboard()
{
    mHeld = false;
}

void EKeyboard::LoadKeyboard()
{
}

void EKeyboard::UnloadKeyboard()
{
}

void EKeyboard::UpdateKeyboard()
{
}

bool EKeyboard::IsKeyboardPresent()
{
    return false;
}

int EKeyboard::GetToggles()
{
    return 0;
}

int EKeyboard::GetModifiers()
{
    return 0;
}

bool EKeyboard::ReadKeyboardEvent(EKeyboardEvent *event)
{
    return false;
}

void EKeyboard::SetLayout(int layout)
{
}
