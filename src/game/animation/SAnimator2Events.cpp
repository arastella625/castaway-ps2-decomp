#include "game/animation/SAnimator2.h"

#include "common/EBoundSphere.h"
#include "common/EGlobal.h"
#include "engine/manager/EControllerManager.h"
#include "engine/manager/EModelManager.h"
#include "engine/manager/EffectsAttachmentManager.h"
#include "engine/resource/ERAnim.h"
#include "engine/resource/ERModel.h"
#include "engine/resource/REffectsAttachment.h"
#include "engine/utility/EVibrate.h"
#include "game/animation/AwarenessManager.h"
#include "engine/manager/EAnimManager.h"
#include "game/animation/EffectsAttachment.h"
#include "game/animation/TweakTools.h"
#include "game/cas/CasSimDescription.h"
#include "game/simulator/core/Interaction.h"
#include "game/simulator/core/Lot.h"
#include "game/simulator/core/Neighborhood.h"
#include "game/simulator/core/SoundPlayer.h"
#include "game/simulator/core2/StackElem.h"
#include "game/simulator/core2/cXPerson.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/ui/core/OptionsRecon.h"
#include "common/StringFunctions.h"
#include "engine/manager/EffectsEmitterManager.h"

// A clip's events, and what they attach to the Sim: particles, props, rumble and outfits.

extern EffectsEmitterManager g_effectsEmitterMan; // 0x582DB8

// A clip's last frame, the word at 0x14 of its resource.
inline int GetLastFrame(const AnimRef *ref)
{
    ERAnim *anim = (ERAnim *)_animman.GetRef(ref->mId);
    return anim ? (int)anim->field_0x14 : 0;
}

// BUG: an attachment without nodes returns without DelRef, so its reference is never dropped.
void SAnimator2::SpawnWaterParticleEffect()
{
    REffectsAttachment *attachment =
        (REffectsAttachment *)g_effectsAttachmentMan.AddRef("isWaterWake", 0, 0);
    if (attachment) {
        if (GetNodes(attachment).size() == 0)
            return;
        const AttachmentNode &node = GetNodes(attachment)[0];
        if (node.GetBoneId() >= 0) {
            AnimParticleData data;
            data.mBone = node.GetBoneId();
            data.mEffect = node.mEffect;
            data.mFlags = node.mFlags;
            data.mFlags |= mPerson->IsSelected() ? AttachmentNode::kSendEmitterPosToForeground : 0;
            EBoneParticle *particle = new EBoneParticle(mPerson, &data, true);
            mWaterParticle = particle;
            particle->mForeground = mPerson->IsSelected() != 0;
        }
        attachment->DelRef();
    }
}

void SAnimator2::EndWaterParticleEffect()
{
    mWaterParticle->SetStopImmediate(false);
    delete mWaterParticle;
    mWaterParticle = 0;
}

#ifdef NON_MATCHING
// 55 of 70 words differ, one register rotation: the game loads each node's value into v0 and
// then copies it to a saved register, and here it is loaded into the saved register directly,
// which swaps s0 and s1 for the rest of the function. Tried: for loops, the locals declared at
// the top or in the loops, an assignment apart from the declaration, the value in a second
// local, GetValue as a static cast, as a local and through the base class.
void SAnimator2::updateParticles()
{
    RBIteratorPtrType *tree = mParticles.Head();
    mPerson->IsSelected();
    while (tree) {
        RBIteratorPtrType *node = ParticleTrees::GetValue(tree)->Head();
        while (node) {
            EBoneParticle *particle = ParticleTree::GetValue(node);
            particle->Update();
            node = ERedBlackTree::Next(node);
            particle->SetForeground(false);
        }
        tree = ERedBlackTree::Next(tree);
    }
    tree = mFXParticles.Head();
    while (tree) {
        RBIteratorPtrType *node = ParticleTrees::GetValue(tree)->Head();
        while (node) {
            EBoneParticle *particle = ParticleTree::GetValue(node);
            particle->Update();
            node = ERedBlackTree::Next(node);
            particle->SetForeground(false);
        }
        tree = ERedBlackTree::Next(tree);
    }
    if (mWaterParticle) {
        mWaterParticle->Update();
        mWaterParticle->SetForeground(false);
    }
}
#endif

void SAnimator2::cleanupParticlesDelayed(ParticleTrees *particles)
{
    for (RBIteratorPtrType *tree = particles->Head(); tree; tree = ERedBlackTree::Next(tree)) {
        for (RBIteratorPtrType *node = ParticleTrees::GetValue(tree)->Head(); node;
             node = ERedBlackTree::Next(node))
            ParticleTree::GetValue(node)->SetStopImmediate(false);
    }
    cleanupParticles(particles);
}

void SAnimator2::cleanupParticlesImmediate(ParticleTrees *particles)
{
    for (RBIteratorPtrType *tree = particles->Head(); tree; tree = ERedBlackTree::Next(tree)) {
        for (RBIteratorPtrType *node = ParticleTrees::GetValue(tree)->Head(); node;
             node = ERedBlackTree::Next(node)) {
            EBoneParticle *particle = ParticleTree::GetValue(node);
            particle->SetStopImmediate(true);
            particle->SetContinueOnSkillStart(false);
        }
    }
    cleanupParticles(particles);
}

// Kind 0x11 starts an effect on a bone or starts it over, 0x12 ends it. The kinds from the clip
// itself, up to 10, follow the bone differently.
void SAnimator2::procBoneParticleEvt(const AnimParticleData *data, anim::PropKind kind)
{
    if (!data)
        return;
    bool attached = kind > 0xa;
    u32 bone = data->mBone;
    u32 effect = data->mEffect;
    ParticleTrees *particles = mAnimFlags & 0x80 ? &mFXParticles : &mParticles;
    ParticleTree *tree = 0;
    if (!particles->Find(bone, &tree)) {
        if (kind == 0x12)
            return;
        tree = new ParticleTree;
        particles->Insert(bone, (u32)tree, false);
        EBoneParticle *particle = new EBoneParticle(mPerson, data, attached);
        particle->mForeground = mPerson->IsSelected() != 0;
        tree->Insert(effect, (u32)particle, false);
    } else {
        EBoneParticle *particle = 0;
        RBIteratorPtrType *node = tree->ERedBlackTree::Find(effect, (u32 *)&particle);
        if (node) {
            if (kind != 0x11) {
                tree->ERedBlackTree::Remove(node);
                particle->SetStopImmediate(false);
                delete particle;
                particle = 0;
            } else {
                particle->RestartEffect();
            }
        } else if (kind != 0x12) {
            EBoneParticle *started = new EBoneParticle(mPerson, data, attached);
            started->mForeground = mPerson->IsSelected() != 0;
            tree->Insert(effect, (u32)started, false);
        }
    }
}

void SAnimator2::AttachParticleEffect(u32 bone, u32 effect, int flags)
{
    if (effect) {
        ParticleTree *tree = 0;
        if (!mParticles.Find(bone, &tree)) {
            AnimParticleData data;
            data.mBone = bone;
            data.mEffect = effect;
            data.mFlags = flags;
            data.mFlags |= mPerson->IsSelected() ? AttachmentNode::kSendEmitterPosToForeground : 0;
            procBoneParticleEvt(&data, (anim::PropKind)0x11);
        }
    }
}

void SAnimator2::DetachParticleEffect(u32 bone, u32 effect, int flags)
{
    if (effect) {
        AnimParticleData data;
        data.mBone = bone;
        data.mEffect = effect;
        data.mFlags = flags;
        data.mFlags |= mPerson->IsSelected() ? AttachmentNode::kSendEmitterPosToForeground : 0;
        procBoneParticleEvt(&data, (anim::PropKind)0x12);
    }
}

void SAnimator2::PreloadBoneParticleEvent(const REffectsAttachment *attachment)
{
    int count = GetNodes(attachment).size();
    for (int i = 0; i < count; i++) {
        const AttachmentNode &node = GetNodes(attachment)[i];
        if (node.mEffect)
            g_effectsEmitterMan.PreloadResource(node.mEffect);
    }
}

void SAnimator2::_handleParticleEvent(const REffectsAttachment *attachment, anim::PropKind kind)
{
    int count = GetNodes(attachment).size();
    for (int i = 0; i < count; i++) {
        const AttachmentNode &node = GetNodes(attachment)[i];
        if (node.mEffect && node.GetBoneId() >= 0) {
            AnimParticleData data;
            data.mBone = node.GetBoneId();
            data.mEffect = node.mEffect;
            data.mFlags = node.mFlags;
            data.mFlags |= mPerson->IsSelected() ? AttachmentNode::kSendEmitterPosToForeground : 0;
            procBoneParticleEvt(&data, kind);
        }
    }
}

// The pad of the player whose Sim this is, if rumble is on in the options.
void SAnimator2::playRumble(const RumbleDataElement *rumble)
{
    int controller = -1;
    EGlobal *globals = Globs::pEORGlobals;
    if (globals->mPlayerPerson && globals->mPlayerPerson->mESimPerson == mESim)
        controller = _pCtrlMan->GetPlayerControllerIndex();
    if (controller != -1 && _globals.mOptionsRecon->mRumbleOn) {
        if (rumble->mTime > 0.001f)
            globals->mVibrate->VibrateAll(controller, rumble->field_0x0,
                                          rumble->field_0x2 * 0.003921569f, rumble->mTime, rumble->mTime);
    }
}

// The names in a footstep sound, "footstep_<surface>_<foot>_<step>". Names ours.
extern const char *gFootstepSurfaceNames[10]; // 0x491EA8  wood, sand, dirt, grass, leaves, mud, pebbles, stone, puddle, slosh
extern const char *gFootstepFootNames[4];     // 0x491E98  bare, shoe, paw, hoof

inline int SAnimator2::GetSurfaceType()
{
    int surface;
    switch (mESim->mSurface & 0xf) {
    case 10:
        surface = 8;
        break;
    case 12:
        surface = 9;
        break;
    case 1:
    case 2:
    case 11:
    default:
        surface = 2;
        break;
    case 3:
        surface = 3;
        break;
    case 4:
        surface = 4;
        break;
    case 5:
        surface = 5;
        break;
    case 6:
        surface = 6;
        break;
    case 7:
        surface = 1;
        break;
    case 8:
        surface = 7;
        break;
    case 9:
        surface = 0;
        break;
    }
    return surface;
}

// A footstep note's sound, by the ground and the foot: a chimp's paw, a boar's hoof, a
// service NPC's shoe, otherwise bare unless the Sim's shoes are not its nude ones. Notes "1"
// and "2" both play "step". Nothing while the Sim swims (locomotion state 1).
void SAnimator2::playFootprint(const char *text)
{
    if (mLocomotionState == 1)
        return;
    int surface = GetSurfaceType();
    if (strcmp(text, "1") == 0 || strcmp(text, "2") == 0)
        text = "step";
    int foot;
    if (mPerson->IsChimp())
        foot = 2;
    else if (mPerson->IsBoar())
        foot = 3;
    else if (mPerson->GetServiceNPC())
        foot = 1;
    else {
        CasSimDescription *desc = (CasSimDescription *)mPerson->GetSimDescription();
        if (!desc)
            return;
        SimBodyPart *part = desc->GetBodyPart((Character::eBodyPart)0x20);
        foot = part->GetClothingSetIndex() != part->GetNudeClothingSetIndex(!mPerson->IsFemale());
    }
    char name[256];
    Sprintf(name, "footstep_%s_%s_%s", gFootstepSurfaceNames[surface], gFootstepFootNames[foot], text);
    GetSoundPlayer()->PerhapsPlayFootstep(name, mPerson->GetID());
}

void SAnimator2::footstepEvent(const char *text)
{
    playFootprint(text);
}

void SAnimator2::HandleIKEvent(const EAnimNote &note)
{
    bool enable = note.mName.Compare("1") == 0;
    IKData *data = 0;
    switch (note.mType) {
    case 0x13:
        data = mIKData[0];
        break;
    case 0x16:
        data = mIKData[3];
        break;
    case 0x15:
        data = mIKData[1];
        break;
    case 0x14:
        data = mIKData[2];
        break;
    }
    data->SetEnableIK(enable);
}

// The oldest event not yet handed to the Sim's tree.
int SAnimator2::DequeueAnimEvent(int *event)
{
    int result = 0;
    if (mAnimEvents.size()) {
        *event = mAnimEvents[0];
        mAnimEvents.erase(mAnimEvents.begin(), mAnimEvents.begin() + 1);
        result = 1;
    }
    return result;
}

// True once the clip's events have all been processed and handed over.
bool SAnimator2::MakeSureAllAnimEventsAreDone(const AnimRef *ref, int &frame)
{
    int last = GetLastFrame(ref);
    if (last >= mEventFrame) {
        processEvents(ref, frame, -1, ((int)mAnimFlags >> 8) & 1, false);
        frame = last + 1;
    }
    return mAnimEvents.size() == 0;
}

void SAnimator2::stopCurAnim(bool restart)
{
    const AnimRef *ref = mCurAnim;
    if (ref) {
        int last = GetLastFrame(ref);
        if (last >= mEventFrame) {
            processEvents(ref, mEventFrame, -1, ((int)mAnimFlags >> 8) & 1, false);
            mEventFrame = last + 1;
        }
    }
    if (restart) {
        mEventFrame = 0;
        field_0x17c = 0.0f;
    }
    mCurAnim = 0;
    mAnimFlags &= ~0x100;
    mAnimEvents.clear();
}

void SAnimator2::Reset()
{
    UnloadDCOptionalMotionAnims();
    UnloadSMOptionalMotionAnims();
    UnloadPendingLongIdleAnim();
    removeAllProps();
    clearImpatientIdleAnimation();
    field_0x198 = 0;
    mAnimEvents.clear();
    mEventFrame = 0;
    mAnimTime = 0.0f;
    if (mCurAnim)
        MakeSureAllAnimEventsAreDone(mCurAnim, mEventFrame);
    mCurAnim = 0;
    mFXAnim = 0;
    mAnimFlags &= 1;
    mRealDir = 0.0f;
    mOutfit = 0;
    field_0x164 = 0.0f;
    if (mPendingAnimID) {
        _animman.DelRefAsync(mPendingAnimID, 1);
        mPendingAnimID = 0;
        mNumPendingAnims--;
    }
    mAwareness->Reset();
}

// An event goes to the local the instruction names, or to parameter 0.
long SAnimator2::ProcessDequeueEvent(const AnimateNewParam *param, int event, StackElem *elem)
{
    if ((param->mFlags >> 5) & 1) {
        int local = param->mEventLocal;
        TREE_CHECK(mPerson, local < elem->mNumLocals, 8, return -1);
        elem->GetLocals()[local] = event;
    } else {
        TREE_CHECK(mPerson, elem->mNumParams > 0, 8, return -1);
        elem->GetParams()[0] = event;
    }
    UpdateAnimationValidityInline();
    return 0;
}

long SAnimator2::TurnOffAnim()
{
    field_0x198 = 0;
    stopCurAnim(true);
    mPerson->SetPersonData(3, 0);
    if (mAnimFlags & 0x400) {
        mAnimFlags &= ~0x400;
        mESim->mAnimController.StopTrack((eTrackFlags)0x800);
        mESim->mAnimController.SetTrackBlendSmooth((eTrackFlags)0x800, 1.0f,
                                                   BlendingTweakTool::kDefaultBlendTime, 0.01f);
    }
    UpdateAnimationValidityInline();
    return 1;
}

void SAnimator2::UpdateAnimationValidity()
{
    UpdateAnimationValidityInline();
}

int SAnimator2::PendingAnimationLoaded(long &result, const AnimateNewParam *param)
{
    if (mPendingAnimID) {
        if (!_animman.GetRef(mPendingAnimID)) {
            result = 2;
            return 0;
        }
        _animman.DelRef(mPendingAnimID, 1);
        mPendingAnimID = 0;
        mNumPendingAnims--;
    }
    return 1;
}

void SAnimator2::ProcessOverrideCarry(bool override)
{
    if (override) {
        mAnimFlags |= 0x400;
        f32 time = 0.0f;
        if (mESim->mAnimController.field_0x74) {
            time = mESim->mAnimController.mTracks[mESim->mAnimController.field_0x78[0]].field_0x78;
            time += time;
        }
        mESim->mAnimController.SetTrackBlendSmooth((eTrackFlags)0x800, 0.0001f, time, 0.01f);
    }
}

void SAnimator2::AddProp(u32 id, bool a)
{
    EPropItem *prop = new EPropItem;
    prop->mId = id;
    prop->mModel = (ERModel *)_modelman.AddRefAsync(id);
    prop->field_0x4 = a;
    mProps.push_back(prop);
}

void SAnimator2::RemoveProp(u32 index)
{
    _modelman.DelRefAsync(mProps[index]->mId, 1);
    delete mProps[index];
    mProps.erase(mProps.begin() + index);
}

void SAnimator2::Dress(const PropRef *prop)
{
    u32 id;
    if (mPerson->IsAdult() && prop->mAdultId)
        id = prop->mAdultId;
    else
        id = prop->mId;
    if (id) {
        Undress(prop);
        AddProp(id, prop->field_0xc != 0);
    }
}

bool SAnimator2::PreloadDress(const PropRef *prop)
{
    u32 id;
    if (mPerson->IsAdult() && prop->mAdultId)
        id = prop->mAdultId;
    else
        id = prop->mId;
    if (!id)
        return false;
    return _modelman.PreloadResource(id) != 0;
}

void SAnimator2::Undress(const PropRef *prop)
{
    u32 id;
    if (mPerson->IsAdult() && prop->mAdultId)
        id = prop->mAdultId;
    else
        id = prop->mId;
    int index = -1;
    for (int i = 0; i < (int)mProps.size(); i++) {
        if (mProps[i]->mId == id) {
            index = i;
            break;
        }
    }
    if (index >= 0)
        RemoveProp(index);
}

void SAnimator2::DrawProps(ERC *erc, bool a, EShader *shader)
{
    if (mESim->HasQueuedOperation())
        return;
    for (int i = 0; i < (int)mProps.size(); i++) {
        if (!mProps[i]->mModel)
            mProps[i]->mModel = (ERModel *)_modelman.GetRef(mProps[i]->mId);
        if ((!a || mProps[i]->field_0x4) && mProps[i]->mModel)
            mProps[i]->mModel->Draw(erc);
    }
}

void SAnimator2::GetCarryHandPosAndDir(EVec3 &pos, EVec3 &dir, EMat4 &mat, u32 hand)
{
    pos = mCarryHandPos;
    dir = mCarryHandDir;
    if (hand == 0)
        mESim->mAnimController.CalcNodeOrient(mBones[0], mat);
    else
        mESim->mAnimController.CalcNodeOrient(mBones[1], mat);
}

void SAnimator2::GetBonePos(SAnimator::BoneIdx bone, EVec3 &pos)
{
    switch (bone) {
    case 3:
        pos = mBone3Pos;
        break;
    case 2:
        pos = mBone2Pos;
        break;
    case 0:
        pos = mCarryHandPos;
        break;
    }
}

// Back into the Sim's own clothes after a costume.
int SAnimator2::wearNormal()
{
    CasSimDescription *description = (CasSimDescription *)mESim->mPerson->GetSimDescription();
    if (mNonCostumedSimDescription) {
        description->CopyFrom(*mNonCostumedSimDescription);
        description->Verify();
        delete mNonCostumedSimDescription;
        mNonCostumedSimDescription = 0;
    }
    mESim->UpdateSimModel();
    return 1;
}

int SAnimator2::setJobModel()
{
    return wearNormal();
}

// Changes into a costume by name, keeping a copy of the Sim's own look for wearNormal.
int SAnimator2::setNewModel(const char *name, bool a, bool b)
{
    CasSimDescription *description = (CasSimDescription *)mESim->mPerson->GetSimDescription();
    if (!description)
        return 0;
    bool inCostume = mNonCostumedSimDescription != 0;
    if (!inCostume) {
        mNonCostumedSimDescription = new CasSimDescription(false);
        mNonCostumedSimDescription->CopyFrom(*description);
    }
    if (!description->ChangeToCostume(name)) {
        if (!inCostume) {
            delete mNonCostumedSimDescription;
            mNonCostumedSimDescription = 0;
        }
        return 0;
    }
    mESim->UpdateSimModel();
    return 1;
}

int SAnimator2::removeCostume()
{
    return 1;
}

// The animation system's axes to the engine's: x and y swapped, and sixteenths of a tile.
inline EVec3 AnimationToEngine(const EVec3 &from)
{
    return EVec3(from.y * 0.0625f, from.x * 0.0625f, from.z * 0.0625f);
}

void SAnimator2::convertAnimationFormatToEngineFormat(const EVec3 &from, EVec3 &to)
{
    to.x = from.y * 0.0625f;
    to.y = from.x * 0.0625f;
    to.z = from.z * 0.0625f;
}

void SAnimator2::GetCurrentSimSphere(EBoundSphere &sphere)
{
    sphere.mCenter = AnimationToEngine(mPos);
    sphere.mRadius = 3.0f;
}

void SAnimator2::GetAnimSimSphere(EBoundSphere &sphere)
{
    sphere.mCenter = mBone3Pos;
    sphere.mRadius = 3.0f;
}

// The clip's events between two times go to eventHandler. A sound event (type 5) is due 400 ms
// early; one due before the clip starts goes out at 0, with how early it is. Played backwards,
// the times count from the clip's end and the events go last first.
void SAnimator2::processEvents(const AnimRef *ref, int frame, int count, bool mirrored, bool b)
{
    const ERAnim *clip = (const ERAnim *)_animman.GetRef(ref->mId);
    int size = 0;
    const AnimNotes *notes = 0;
    if (clip) {
        size = GetNotes(clip)->mSize;
        notes = GetNotes(clip);
    }
    int lead;
    if (b == 1)
        mAnimFlags |= 0x80;
    else
        mAnimFlags &= ~0x80;
    if (!mirrored) {
        for (int i = 0; i < size; i++) {
            lead = 0;
            if ((*notes)[i].mType == 5)
                lead = 400;
            int time = (*notes)[i].field_0x0 - lead;
            int early = 0;
            if (time < 0) {
                early = time;
                time = 0;
            }
            if (time >= frame && (count < 0 || time < frame + count))
                eventHandler((*notes)[i], i, early);
        }
    } else {
        int length = 0;
        if (clip)
            length = (int)clip->field_0x14;
        int last = length - frame;
        for (int i = size - 1; i >= 0; i--) {
            lead = 0;
            if ((*notes)[i].mType == 5)
                lead = 400;
            int time = (*notes)[i].field_0x0 - lead;
            int early = 0;
            if (time < 0) {
                early = time;
                time = 0;
            }
            if (time <= last && (count < 0 || time > last - count))
                eventHandler((*notes)[i], i, early);
        }
    }
}

#ifdef NON_MATCHING
// 42 of 111 words differ: the game loads mPerson, unused, for types 13 to 15, where the Wii's
// HandleEffectNote runs its camera effects. Here the load goes with the empty body, which also
// swaps the registers of `this` and the note. Tried: eleven bodies for HandleEffectNote, with
// tests, loops and counters on the person. A volatile read keeps the load (27 of 114).
// Wii: a function in the animation code's unnamed namespace. Its body is gone on PS2.
static inline void HandleEffectNote(cXPerson *person, const EAnimNote &note, anim::PropKind kind)
{
    if (!person)
        return;
}

// One event of a clip, by its type: footsteps, sounds, numbers for the tree that started the
// clip, rumble, particles and inverse kinematics.
void SAnimator2::eventHandler(const EAnimNote &note, int a, int b)
{
    ERQuickdata *database = GetObjectFolder()->mDatabase;
    int event = 0;
    switch (note.mType) {
    case 0:
        break;
    case 1:
        footstepEvent(note.mName.c_str());
        break;
    case 5:
        PlayBySource(note.mName.c_str(), mPerson->GetID(), b);
        break;
    case 6:
        event = AtoI(note.mName.c_str());
        mAnimEvents.push_back(event);
        break;
    case 7: {
        const ERQTable *table = database->GetTable("RumbleDataElement");
        const RumbleDataElement *rumble = (const RumbleDataElement *)database->GetRow(table, note.mName.c_str());
        if (rumble)
            playRumble(rumble);
        break;
    }
    case 9:
        mPerson->GetCurrentAction()->GetStackObjectOutOfLine()->GetISimInstance();
        break;
    case 10:
    case 16:
    case 17:
    case 18: {
        REffectsAttachment *attachment = (REffectsAttachment *)g_effectsAttachmentMan.AddRef(note.mName.c_str(), 0, 0);
        if (attachment) {
            if (GetNodes(attachment).size())
                _handleParticleEvent(attachment, (anim::PropKind)note.mType);
            attachment->DelRef();
        }
        break;
    }
    case 13:
        HandleEffectNote(mPerson, note, (anim::PropKind)0xe);
        break;
    case 14:
        HandleEffectNote(mPerson, note, (anim::PropKind)0xd);
        break;
    case 15:
        HandleEffectNote(mPerson, note, (anim::PropKind)0xf);
        break;
    case 19:
    case 20:
    case 21:
    case 22:
        HandleIKEvent(note);
        break;
    }
}
#endif

void IKData::SetEnableIK(bool enable)
{
    if (!(mEnabled = enable))
        field_0x2b4 = 0;
}

#ifdef NON_MATCHING
// 31 words differ, two shapes tried: the game builds the result once more on the stack.
// The Sim's position in the engine's axes.
EVec3 PersonAnimator::GetEngineFormatPos()
{
    EVec3 result;
    EVec3 pos = ((SAnimator2 *)this)->mPos;
    result = AnimationToEngine(pos);
    return result;
}
#endif
