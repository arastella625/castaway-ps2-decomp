#include "game/level/EIDirLight.h"
#include "game/level/EIPointLight.h"
#include "game/level/EISpotLight.h"

// Each Destruct contains the class's destructor, which is EILight's (see EILightDestruct.cpp).
inline EILight::~EILight()
{
}

void EIPointLight::Destruct(EIPointLight *object)
{
    object->EIPointLight::~EIPointLight();
}

void EIPortalPointLight::Destruct(EIPortalPointLight *object)
{
    object->EIPortalPointLight::~EIPortalPointLight();
}

void EIPointAmbLight::Destruct(EIPointAmbLight *object)
{
    object->EIPointAmbLight::~EIPointAmbLight();
}

void EIDirLight::Destruct(EIDirLight *object)
{
    object->EIDirLight::~EIDirLight();
}

void EIAmbLight::Destruct(EIAmbLight *object)
{
    object->EIAmbLight::~EIAmbLight();
}

void EISpotLight::Destruct(EISpotLight *object)
{
    object->EISpotLight::~EISpotLight();
}
