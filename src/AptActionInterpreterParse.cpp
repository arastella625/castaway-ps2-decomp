// AptActionInterpreter::_parseStream, in AptActionInterpreter.cpp on the Wii. Its own file here,
// because rebuild.py takes one jump table a file.
#define EASTRINGC_DEFER_INLINES
#include "AptActionInterpreter.h"
#include "AptScriptFunction1.h"
#include "AptScriptFunction2.h"
#include "AptActions.h"
#include "AptFile.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptBoolean.h"
#include "AptInteger.h"
#include "AptFloat.h"
#include "StringPool.h"

// Takes a record of the given type off the stream.
#define NEXT_RECORD(Type, record)                  \
    stream = (unsigned char *)alignStream(stream); \
    unsigned char *start = stream;                 \
    stream += sizeof(Type);                        \
    Type *record = (Type *)start

// Between an offset in the movie's data and a pointer; 0 stays 0.
#define MAKE_OFFSET(pointer, base) \
    if (pointer)                   \
    *(unsigned int *)&(pointer) -= (unsigned int)(base)
#define MAKE_POINTER(pointer, base) \
    if (pointer)                    \
    *(unsigned int *)&(pointer) = (unsigned int)(base) + *(unsigned int *)&(pointer)
#define CONVERT(pointer)            \
    if (unresolve) {                \
        MAKE_OFFSET(pointer, data); \
    } else {                        \
        MAKE_POINTER(pointer, data); \
    }

// Prepares a loaded movie's actions to run: offsets become pointers, and the push actions'
// numbers of constants become the values. With no constants it does the reverse, before the
// movie's file is given back.
void AptActionInterpreter::_parseStream(unsigned char *stream, unsigned char *data, AptConstFile *constants, int *count)
{
    int unresolve = constants == 0;
    gpValuesToRelease->ReleaseValues();
    int opcode;
    while ((opcode = *stream++) != 0) {
        switch (opcode) {
        case -1:
            break;
        case 0xA2:
            stream += 1;
            break;
        case 0xAE:
        case 0xAF:
        case 0xB0:
        case 0xB1:
        case 0xB2:
        case 0xB3:
        case 0xB5:
            stream += 1;
            break;
        case 0xA3:
        case 0xB6:
            stream += 2;
            break;
        case 0xB4:
        case 0xB7:
            stream += 4;
            break;
        case 0xA1:
        case 0xA4:
        case 0xA5:
        case 0xA6:
        case 0xA7: {
            NEXT_RECORD(char *, text);
            CONVERT(*text);
            break;
        }
        case 0x88:
        case 0x96: {
            NEXT_RECORD(AptConstantPool, push);
            if (!unresolve) {
                MAKE_POINTER(push->mItems, data);
            }
            if (unresolve) {
                for (int i = 0; i < push->mCount; i++) {
                    AptValue *value = push->mItems[i];
                    if (value->isString())
                        StringPool::RemoveFromPool(value->c_string());
                    else
                        value->Release(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x1C5);
                    push->mItems[i] = (AptValue *)*count;
                    (*count)++;
                    if (i % 16 == 0)
                        gpValuesToRelease->ReleaseValues();
                }
            } else {
                for (int i = 0; i < push->mCount; i++) {
                    AptValue *value = 0;
                    int index = (int)push->mItems[i];
                    (*count)++;
                    if (constants->mConstants[index].mType == 1) {
                        MAKE_POINTER(constants->mConstants[index].mString, constants);
                        value = StringPool::GetFromPool(constants->mConstants[index].mString);
                        MAKE_OFFSET(constants->mConstants[index].mString, constants);
                    } else if (constants->mConstants[index].mType == 6) {
                        value = AptFloat::Create(constants->mConstants[index].mFloat);
                    } else if (constants->mConstants[index].mType == 7) {
                        value = AptInteger::Create(constants->mConstants[index].mInteger);
                    } else if (constants->mConstants[index].mType == 8) {
                        value = new AptLookup(constants->mConstants[index].mInteger);
                    } else if (constants->mConstants[index].mType == 5) {
                        value = AptBoolean::Create(constants->mConstants[index].mInteger != 0);
                    } else if (constants->mConstants[index].mType == 4) {
                        value = new AptRegister(constants->mConstants[index].mInteger);
                    } else if (constants->mConstants[index].mType == 3) {
                        value = gpUndefinedValue;
                    }
                    push->mItems[i] = value;
                    if (!value->isString())
                        value->AddRef(__PRETTY_FUNCTION__, APTACTIONINTERPRETER_FILE, 0x20F);
                    if (i % 16 == 0)
                        gpValuesToRelease->ReleaseValues();
                }
            }
            if (unresolve) {
                MAKE_OFFSET(push->mItems, data);
            }
            break;
        }
        case 0x81: {
            NEXT_RECORD(int, frame);
            break;
        }
        case 0x83: {
            NEXT_RECORD(AptAction_GetURL, url);
            CONVERT(url->mUrl);
            CONVERT(url->mTarget);
            break;
        }
        case 0x87:
        case 0x99: {
            NEXT_RECORD(int, number);
            break;
        }
        case 0x9D:
        case 0x9F: {
            NEXT_RECORD(int, number);
            break;
        }
        case 0x8B: {
            NEXT_RECORD(char *, target);
            CONVERT(*target);
            break;
        }
        case 0x8C: {
            NEXT_RECORD(char *, label);
            CONVERT(*label);
            break;
        }
        case 0x9B: {
            NEXT_RECORD(AptAction_DefineFunction, function);
            CONVERT(function->mName);
            if (!unresolve) {
                MAKE_POINTER(function->mArguments, data);
            }
            for (int i = 0; i < function->mNumArguments; i++) {
                CONVERT(function->mArguments[i]);
            }
            if (unresolve) {
                MAKE_OFFSET(function->mArguments, data);
            }
            if (unresolve) {
                function->mConstantPool.mCount = APT_NO_CONSTANT_COUNT;
                function->mConstantPool.mItems = (AptValue **)APT_NO_CONSTANT_ITEMS;
            }
            break;
        }
        case 0xB8: {
            NEXT_RECORD(int, number);
            break;
        }
        case 0x94: {
            NEXT_RECORD(unsigned char *, end);
            if (unresolve)
                *(unsigned int *)end -= (unsigned int)stream;
            else
                *(unsigned int *)end = (unsigned int)stream + *(unsigned int *)end;
            break;
        }
        case 0x8E: {
            NEXT_RECORD(AptAction_DefineFunction2, function);
            CONVERT(function->mName);
            if (!unresolve) {
                MAKE_POINTER(function->mArguments, data);
            }
            for (int i = 0; i < function->mNumArguments; i++) {
                CONVERT(function->mArguments[i].mName);
            }
            if (unresolve) {
                MAKE_OFFSET(function->mArguments, data);
            }
            if (unresolve) {
                function->mConstantPool.mCount = APT_NO_CONSTANT_COUNT;
                function->mConstantPool.mItems = (AptValue **)APT_NO_CONSTANT_ITEMS;
            }
            break;
        }
        case 0x8F: {
            NEXT_RECORD(AptAction_TryCatchFinallyBlock, block);
            if (!block->putCaughtObjectInRegister()) {
                CONVERT(block->mName);
            }
            break;
        }
        case 0xB9:
            break;
        }
        gpValuesToRelease->ReleaseValues();
    }
}
