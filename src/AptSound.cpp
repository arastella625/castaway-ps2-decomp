#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptSound.h"
#include "_Apt.h"
#include "EAStringC.h"
#include "Apt.h"
#include "AptCIH.h"
#include "AptNativeFunction.h"

#define APTSOUND_CPP APT_SOURCE_DIR "AptSound.cpp"

inline unsigned int SoundMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *SoundMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 11 && length >= 4) {
        int key = hash(text, length);
        if (key <= 11 && key >= 0) {
            const char *name = sNames[key].mName;
            if (*text == *name && !strcmp(text + 1, name + 1))
                return &sNames[key];
        }
    }
    return 0;
}

inline int AptValue::isSound() const
{
    int result = 0;
    if (getVtblIndex() == 0x15 && !isUndefined())
        result = 1;
    return result;
}

AptSound::AptSound(AptCIH *clip) : AptObject((AptVirtualFunctionTable_Indices)0x15, 8)
{
    mSound = 0;
    mOwner = clip->mCharacterInst->mCharacter->mOwner;
    mName = 0;
}

AptValue *AptSound::sMethod_attachSound(AptValue *self, int count)
{
    if (self->isSound()) {
        AptValue *value = gAptActionInterpreter.stackAt(0);
        EAStringC name;
        AptSound *sound = (AptSound *)self;
        AptCharacterAnimation *animation = &sound->mOwner->mAnimation;
        value->toString(name);
        for (int i = 0; i < animation->mExportCount; i++) {
            if (name.EqualNoCase(animation->mExports[i].mName)) {
                AptCharacter *character = animation->mCharacters[animation->mExports[i].mCharacter];
                if (character->mType == 6) {
                    sound->mSound = character->mSound;
                    sound->mName = animation->mExports[i].mName;
                }
                break;
            }
        }
    }
    return gpUndefinedValue;
}

AptValue *AptSound::sMethod_start(AptValue *self, int count)
{
    if (self->isSound()) {
        AptSound *sound = (AptSound *)self;
        if (sound->mSound)
            gAptFuncs.mStartSound(sound->mSound, sound->mName);
    }
    return gpUndefinedValue;
}

AptValue *AptSound::sMethod_stop(AptValue *self, int count)
{
    return gpUndefinedValue;
}

void AptSound::CleanNativeFunctions()
{
    APT_RELEASE_NATIVE_METHOD(attachSound, APTSOUND_CPP, 0x39)
    APT_RELEASE_NATIVE_METHOD(stop, APTSOUND_CPP, 0x3a)
    APT_RELEASE_NATIVE_METHOD(start, APTSOUND_CPP, 0x3b)
}

AptValue *AptSound::objectMemberLookup(AptValue *context, const AptNativeString *name) const
{
    const AptMemberName *member = context ? SoundMembersIndex::in_word_set(name->c_str(), name->Size()) : 0;
    if (member) {
        switch (member->mCode) {
        case 1:
            APT_NATIVE_METHOD(attachSound, APTSOUND_CPP, 0x8d)
        case 2:
            APT_NATIVE_METHOD(start, APTSOUND_CPP, 0x92)
        case 3:
            APT_NATIVE_METHOD(stop, APTSOUND_CPP, 0x97)
        }
    }
    return 0;
}

AptSound::~AptSound()
{
}
