#define EFFECTSPRERENDERVISITOR_DEFINES_DESTRUCTOR
#include "game/GameEffectsManager.h"

EffectsPreRenderVisitor::~EffectsPreRenderVisitor()
{
}

bool EffectsPreRenderVisitor::Visit(Effects::Effect &effect)
{
    return true;
}

bool EffectsPreRenderVisitor::Visit(Effects::EffectsSequencer &sequencer)
{
    return true;
}
