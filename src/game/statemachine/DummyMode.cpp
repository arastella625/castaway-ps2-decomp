#include "game/statemachine/DummyMode.h"

DummyMode::DummyMode()
{
    mState = EGameStateId(2);
}

// Wii: calls EGameState's destructor and operator delete; PS2 inlines both.
DummyMode::~DummyMode()
{
}

void DummyMode::Init(int a)
{
}

void DummyMode::Reset(int a)
{
}

void DummyMode::Update()
{
}

void DummyMode::Draw(ERC *a)
{
}
