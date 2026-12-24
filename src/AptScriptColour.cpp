#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "AptScriptColour.h"
#include "_Apt.h"
#include "AptInteger.h"
#include "EAStringC.h"
#include "StringPool.h"
#include "AptNativeFunction.h"

#define APTSCRIPTCOLOUR_CPP APT_SOURCE_DIR "AptObject/AptScriptColour.cpp"

// Only a clip or a text field has a colour. For another kind of instance mClip is left as it was.
AptScriptColour::AptScriptColour(AptValue *clip) : AptObject((AptVirtualFunctionTable_Indices)0x1a, 8)
{
    if (clip->isCIH(false)) {
        if (clip->c_cih(false)->isSpriteInstBase(false) || clip->c_cih(false)->isTextInst()) {
            mClip = clip->c_cih(false);
            mClip->AddRef(__PRETTY_FUNCTION__, APTSCRIPTCOLOUR_CPP, 0x39);
        }
    } else {
        mClip = 0;
    }
}

void AptScriptColour::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(setRGB, APTSCRIPTCOLOUR_CPP, 0x70)
    APT_RELEASE_NATIVE_METHOD(getRGB, APTSCRIPTCOLOUR_CPP, 0x71)
    APT_RELEASE_NATIVE_METHOD(getTransform, APTSCRIPTCOLOUR_CPP, 0x72)
    APT_RELEASE_NATIVE_METHOD(setTransform, APTSCRIPTCOLOUR_CPP, 0x73)
}

AptValue *AptScriptColour::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    if (!name->CompareNoCase(*StringPool::GetString(0x88))) {
        APT_NATIVE_METHOD(setRGB, APTSCRIPTCOLOUR_CPP, 0x8d)
    }
    if (!name->CompareNoCase(*StringPool::GetString(0x45))) {
        APT_NATIVE_METHOD(getRGB, APTSCRIPTCOLOUR_CPP, 0x91)
    }
    if (!name->CompareNoCase(*StringPool::GetString(0x49))) {
        APT_NATIVE_METHOD(getTransform, APTSCRIPTCOLOUR_CPP, 0x95)
    }
    if (!name->CompareNoCase(*StringPool::GetString(0x8b))) {
        APT_NATIVE_METHOD(setTransform, APTSCRIPTCOLOUR_CPP, 0x99)
    }
    return 0;
}

#ifdef NON_MATCHING
// All 59 words line up; ours has three more nops, after each int's mtc1.
// The colour offsets are what setRGB sets; the multipliers go to 0 so only they show.
AptValue *AptScriptColour::sMethod_setRGB(AptValue *self, int count)
{
    AptValue *value = gAptActionInterpreter.stackAt(0);
    AptCIH *clip = ((AptScriptColour *)self)->mClip;
    if (clip) {
        int rgb = value->toInteger();
        float red = (int)(((unsigned int)rgb >> 16) & 0xFF);
        float green = (rgb & 0xFF00) >> 8;
        float blue = rgb & 0xFF;
        clip->setProceduralProperty(AptProceduralProperty_Red, red, false);
        clip->setProceduralProperty(AptProceduralProperty_Green, green, false);
        clip->setProceduralProperty(AptProceduralProperty_Blue, blue, false);
        clip->mColorTransform.mMul[1] = 0.0f;
        clip->mColorTransform.mMul[2] = 0.0f;
        clip->mColorTransform.mMul[3] = 0.0f;
        clip->setASChanged(1);
    }
    return gpUndefinedValue;
}
#endif

AptValue *AptScriptColour::sMethod_getRGB(AptValue *self, int count)
{
    AptCIH *clip = ((AptScriptColour *)self)->mClip;
    if (clip) {
        int rgb = (int)clip->GetProceduralProperty(AptProceduralProperty_Red) << 16;
        rgb |= (int)clip->GetProceduralProperty(AptProceduralProperty_Green) << 8;
        rgb |= (int)clip->GetProceduralProperty(AptProceduralProperty_Blue);
        return AptInteger::Create(rgb);
    }
    return gpUndefinedValue;
}

// The multipliers as percentages, then the offsets as 0 to 255.
AptValue *AptScriptColour::sMethod_getTransform(AptValue *self, int count)
{
    if (count > 0)
        return gpUndefinedValue;
    AptCIH *clip = ((AptScriptColour *)self)->mClip;
    if (clip->getIsDefined()) {
        AptObject *transform = new AptObject((AptVirtualFunctionTable_Indices)0x1B, 8);
        AptValue *number = AptInteger::Create((int)(clip->mColorTransform.mMul[1] * 100.0f)); // ra
        transform->Set(StringPool::GetString(0x7a), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mMul[2] * 100.0f)); // ga
        transform->Set(StringPool::GetString(0x3a), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mMul[3] * 100.0f)); // ba
        transform->Set(StringPool::GetString(0x25), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mMul[0] * 100.0f)); // aa
        transform->Set(StringPool::GetString(0x1d), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mAdd[1] * 255.0f)); // rb
        transform->Set(StringPool::GetString(0x7c), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mAdd[2] * 255.0f)); // gb
        transform->Set(StringPool::GetString(0x3b), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mAdd[3] * 255.0f)); // bb
        transform->Set(StringPool::GetString(0x26), number);
        number = AptInteger::Create((int)(clip->mColorTransform.mAdd[0] * 255.0f)); // ab
        transform->Set(StringPool::GetString(0x1e), number);
        return transform;
    }
    return gpUndefinedValue;
}

#ifdef NON_MATCHING
// All 153 words line up; ours has sixteen more nops, after each mtc1.
AptValue *AptScriptColour::sMethod_setTransform(AptValue *self, int count)
{
    if (count <= 0)
        return gpUndefinedValue;
    AptValue *argument = gAptActionInterpreter.stackAt(0);
    AptCIH *clip = ((AptScriptColour *)self)->mClip;
    if (clip->isUndefined())
        return gpUndefinedValue;
    if (argument->getIsDefined()) {
        if (argument->isObject()) {
            AptObject *transform = argument->c_object();
            AptValue *value = transform->Lookup(StringPool::GetString(0x7a)); // ra
            if (value)
                clip->mColorTransform.mMul[1] = value->toInteger() * 0.01f;
            value = transform->Lookup(StringPool::GetString(0x7c)); // rb
            if (value)
                clip->mColorTransform.mAdd[1] = value->toInteger() * (1.0f / 255.0f);
            value = transform->Lookup(StringPool::GetString(0x3a)); // ga
            if (value)
                clip->mColorTransform.mMul[2] = value->toInteger() * 0.01f;
            value = transform->Lookup(StringPool::GetString(0x3b)); // gb
            if (value)
                clip->mColorTransform.mAdd[2] = value->toInteger() * (1.0f / 255.0f);
            value = transform->Lookup(StringPool::GetString(0x25)); // ba
            if (value)
                clip->mColorTransform.mMul[3] = value->toInteger() * 0.01f;
            value = transform->Lookup(StringPool::GetString(0x26)); // bb
            if (value)
                clip->mColorTransform.mAdd[3] = value->toInteger() * (1.0f / 255.0f);
            value = transform->Lookup(StringPool::GetString(0x1d)); // aa
            if (value)
                clip->mColorTransform.mMul[0] = value->toInteger() * 0.01f;
            value = transform->Lookup(StringPool::GetString(0x1e)); // ab
            if (value)
                clip->mColorTransform.mAdd[0] = value->toInteger() * (1.0f / 255.0f);
        }
    }
    return gpUndefinedValue;
}
#endif

void AptScriptColour::RegisterReferences() const
{
    AptObject::RegisterReferences();
    if (mClip)
        sReferenceRegistrationCb(this, mClip, "CIH");
}

void AptScriptColour::DestroyGCPointers()
{
    if (mClip)
        mClip->Release(__PRETTY_FUNCTION__, APTSCRIPTCOLOUR_CPP, 0x156);
    mClip = 0;
    AptObject::DestroyGCPointers();
}
