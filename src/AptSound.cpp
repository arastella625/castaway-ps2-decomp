#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptSound.h"
#include "_Apt.h"
#include "EAStringC.h"
#include "Apt.h"
#include "AptCIH.h"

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
