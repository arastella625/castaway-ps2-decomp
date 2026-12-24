// The part of AptAnimation.cpp that turns a movie file's offsets into pointers, before the
// rest. In a file of its own because the rebuild takes one switch table per object.
#include "AptActionInterpreter.h"
#include "AptCIH.h"
#include "AptFile.h"
#include "AptLoader.h"
#include "Apt.h"

#define FIXUP(type, pointer)                         \
    if (pointer)                                     \
    (pointer) = (type)((int)data + (int)(pointer))

#ifdef NON_MATCHING
// 346 of 350 words aligned (ours has 349): the game loads the high halves of two globals' addresses
// before the import loop. Matches when the compiler gets -mvu0-use-vf0-vf31, which lets it move more constants
// out of loops.
void AptCharacterAnimation::Fixup(void *data, AptConstFile *constants, void *handle)
{
    int i;
    FIXUP(AptCharacter **, mCharacters);
    FIXUP(Export *, mExports);
    for (i = 0; i < mExportCount; i++)
        FIXUP(const char *, mExports[i].mName);

    for (i = 0; i < mCharacterCount; i++) {
        FIXUP(AptCharacter *, mCharacters[i]);
        if (mCharacters[i]) {
            mCharacters[i]->mOwner = mCharacters[0];
            switch (mCharacters[i]->mType) {
            case 1:
                mCharacters[i]->mShape.mShape = gAptFuncs.mLoadShape(handle, i);
                break;
            case 2:
                FIXUP(const char *, mCharacters[i]->mText.mText);
                FIXUP(const char *, mCharacters[i]->mText.mVariable);
                break;
            case 3:
                FIXUP(const char *, mCharacters[i]->mFont.mName);
                FIXUP(AptCharacter **, mCharacters[i]->mFont.mGlyphs);
                break;
            case 4:
                FIXUP(void *, mCharacters[i]->mButton.field_0x1C);
                FIXUP(void *, mCharacters[i]->mButton.field_0x20);
                FIXUP(AptButtonRecord *, mCharacters[i]->mButton.mRecords);
                FIXUP(AptButtonAction *, mCharacters[i]->mButton.mActions);
                for (int j = 0; j < mCharacters[i]->mButton.mActionCount; j++) {
                    FIXUP(unsigned char *, mCharacters[i]->mButton.mActions[j].mStream);
                    AptActionInterpreter::resolveStream(mCharacters[i]->mButton.mActions[j].mStream,
                                                        (unsigned char *)data, constants, &field_0x30);
                }
                FIXUP(AptCharacter **, mCharacters[i]->mButton.mSounds);
                break;
            case 6: {
                const char *name = 0;
                for (int j = 0; j < mExportCount; j++) {
                    if (mExports[j].mCharacter == i)
                        name = mExports[j].mName;
                }
                mCharacters[i]->mSound = gAptFuncs.mLoadSound(handle, i, name);
                break;
            }
            case 7:
                mCharacters[i]->mBitmap = gAptFuncs.mLoadBitmap(handle, i);
                break;
            case 5:
                mCharacters[i]->mMovie.resolve((unsigned char *)data, constants, &field_0x30);
                break;
            case 9:
                mCharacters[i]->mMovie.resolve((unsigned char *)data, constants, &field_0x30);
                break;
            case 10:
                FIXUP(AptStaticTextRecord *, mCharacters[i]->mStaticText.mRecords);
                for (int j = 0; j < mCharacters[i]->mStaticText.mRecordCount; j++)
                    FIXUP(void *, mCharacters[i]->mStaticText.mRecords[j].field_0x34);
                break;
            case 8:
            case 11:
            case 12:
                break;
            }
        }
    }

    FIXUP(Import *, mImports);
    for (i = 0; i < mImportCount; i++) {
        FIXUP(const char *, mImports[i].mMovie);
        FIXUP(const char *, mImports[i].mName);
        mImports[i].mFile = gpLoader->Load(EAStringC(mImports[i].mMovie));
    }
}
#endif

void AptCharacterAnimation::Resolve(void *data, AptConstFile *constants, void *handle)
{
    if (constants->mConstants)
        constants->mConstants = (void *)((int)constants + (int)constants->mConstants);
    field_0x30 = 0;
    Fixup(data, constants, handle);
    if (constants->mConstants)
        constants->mConstants = (void *)((int)constants->mConstants - (int)constants);
}

int AptCharacterAnimation::UnmapCharacter(AptCharacter *character)
{
    for (int i = 0; i < mCharacterCount; i++) {
        if (mCharacters[i] == character)
            return i;
    }
    return -1;
}
