#include "game/level/EILight.h"

// Destruct contains the destructor, which the game also has out of line (EILight.cpp).
inline EILight::~EILight()
{
}

void EILight::Destruct(EILight *object)
{
    object->EILight::~EILight();
}
