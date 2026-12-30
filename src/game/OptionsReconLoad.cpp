#include "common/ReconBuffer.h"
#include "game/simulator/core2/SimpleReconObject.h"
#include "game/ui/core/OptionsRecon.h"

// The vtable and its functions are the game's copies (0x4DC030).
extern template class SimpleReconObject<OptionsRecon>;

template <> void ReconLoadObject(OptionsRecon *object, Memory::HandleNode *node, int type, int *version)
{
    SimpleReconObject<OptionsRecon> recon(object, type);
    ReconBuilder builder;
    builder.Reconstitute(&recon, node, version);
}
