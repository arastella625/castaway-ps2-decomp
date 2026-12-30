#include "engine/core/EClockMan.h"
#include "game/animation/QTimer.h"
#include "game/animation/SAnimator2.h"
#include "game/cas/CasSimDescription.h"
#include "game/cas/SimImageMaker.h"
#include "game/cas/SimModelTSC6.h"
#include "game/simulator/core/ObjSelector.h"
#include "game/simulator/core2/cXPerson.h"

// Draws the Sim's head for the menus. The timer was for a debug message that is gone.
void ESim::CreateThumbnail()
{
    QTimer timer;
    timer.field_0x4 = _pClockMan->GetSec(&_sysclock);
    if (mModelLoaded && mSimModel) {
        SimImageMaker maker(mSimModel);
        maker.SetSpecies(mSimModel->GetSimDescription()->GetSpecies());
        maker.SetImageModels(Sim::IMAGE_MODEL_SET_PORTRAIT);
        ETexture *image = maker.CreateImage(false);
        mPerson->GetSelector()->SetThumbnail(image);
    }
}
