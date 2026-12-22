#include "game/simulator/core2/SeqResFile.h"
#include "game/simulator/core/IFFResFile2.h"
#include "game/simulator/objectdata/XObjLang.h"
#include "game/simulator/utility/StackString.h"

// BUG: each falls back on a virtual call of _dyncastimpl through the base, which lands on the
// same override again, so an ID the class does not answer recurses until the stack runs out.
// Both builds compile it as a call through vtable slot 1; the base's own body is never reached.

iResFile *SeqResFile::_dyncastimpl(SCID id)
{
    if (id == 0xe)
        return this;
    return ((iResFile *)this)->_dyncastimpl(id);
}

iResFile *StdResFile::_dyncastimpl(SCID id)
{
    if (id == 0xd)
        return this;
    return ((SeqResFile *)this)->_dyncastimpl(id);
}

iResFile *ObjResFile::_dyncastimpl(SCID id)
{
    if (id == 0xc)
        return this;
    return ((SeqResFile *)this)->_dyncastimpl(id);
}

int ObjResFile::Open(const StringBuffer &name)
{
    int result = StdResFile::Open(name);
    if (result == 0)
        GetObjectFolder()->CreatingResFile(this);
    return result;
}

ObjResFile::~ObjResFile()
{
    GetObjectFolder()->DeletingResFile(this);
}

int EdithResFile::Open(const StringBuffer &name)
{
    int result = SeqResFile::Open(name);
    if (result != 0)
        return result;
    return 0;
}

// ChainResFile closes its files; the sequence then deletes them.
int SeqResFile::Close()
{
    int result = ChainResFile::Close();
    while (CountFiles()) {
        iResFile *file = GetFile(0);
        RemoveFile(file);
        delete file;
    }
    return result;
}

// The first file's name without its extension.
void SeqResFile::GetFileName(StringBuffer &name)
{
    if (ValidFile()) {
        StackString<260> path;
        StackString<260> extension;
        GetFile(0)->GetFileName(path);
        ExtractExtension(path, name, extension);
    }
}

// Deletes its files, last first.
SeqResFile::~SeqResFile()
{
    for (int i = CountFiles() - 1; i >= 0; i--) {
        iResFile *file = GetFile(i);
        RemoveFile(file);
        delete file;
    }
}

// Wii's name. Puts the spec's extension on the path. False when the spec has none, or when the path
// already has a different one.
int TryCatExtension(StackString<260> &path, SeqResFile::OpenSpec *spec)
{
    if (spec->mType == 0)
        return 0;
    if (spec->mExtension.length() < 2 || spec->mExtension.charAt(0) != '.')
        return 0;
    StackString<260> wanted(spec->mExtension);
    StackString<260> extension;
    StackString<260> name;
    ExtractExtension(path, name, extension);
    if (extension.length() > 0)
        return extension.compareNoCase(wanted) == 0;
    StackString<260> fileName;
    ExtractFileName(name, fileName);
    if (fileName.length() == 0)
        return 0;
    path.copy(name);
    path.append(wanted, -1);
    return 1;
}

inline iResFile *SeqResFile::MakeResFile(int type)
{
    iResFile *file = 0;
    switch (type) {
    case 2:
        file = new IFFResFile2;
        break;
    case 3:
        file = new IFFBehResFile;
        break;
    case 4:
        file = new IFFBehResFile;
        break;
    }
    return file;
}

// BUG: the last argument is the array of names itself, cast to a pointer to one, so a failure
// copies the extension through the first name's text pointer, count * 0x28 bytes on.
inline int SeqResFile::CreateIResFile(iResFile *file, const StringBuffer &name, int index, int &count,
                                      StackString<32> **failed)
{
    int result = -250;
    if (file) {
        StackString<260> path;
        path.copy(name);
        int error = -250;
        OpenSpec *spec = &mSpecs[index];
        if (TryCatExtension(path, spec))
            error = file->Create(path);
        if (error)
            result = error;
        else
            (*failed)[count++].copy(spec->mExtension);
        delete file;
        if (result == -43)
            return result;
    }
    return result;
}

inline int SeqResFile::DeleteIResFile(iResFile *file, const StringBuffer &name, int index)
{
    int result = -250;
    if (file) {
        StackString<260> path;
        path.copy(name);
        int error = -250;
        if (TryCatExtension(path, &mSpecs[index]))
            error = file->Delete(path);
        if (error)
            result = error;
        delete file;
        if (result == -94 || result == -45)
            return result;
    }
    return result;
}

inline int SeqResFile::OpenIResFile(iResFile *file, const StringBuffer &name, int index, int *opened)
{
    int result = -250;
    if (file) {
        StackString<260> path;
        path.copy(name);
        int error = -250;
        if (TryCatExtension(path, &mSpecs[index]))
            error = file->Open(path);
        if (!(error && !file->ValidFile()) && !error)
            file->ValidFile(); // the result is not used
        if (error) {
            result = error;
            delete file;
        } else {
            AddFile(file);
            *opened = 1;
        }
    }
    return result;
}

// Makes each file of the sequence, passing over an extension it has noted. 0 when any was noted.
int SeqResFile::Create(const StringBuffer &name)
{
    int result = -250;
    StackString<32> names[8];
    int count = 0;
    for (int i = 0; mSpecs[i].mType; i++) {
        bool found = false;
        for (int j = 0; j < count; j++) {
            StackString<32> extension;
            extension.copy(mSpecs[i].mExtension);
            if (names[j].compareNoCase(extension) == 0) {
                found = true;
                break;
            }
        }
        if (!found)
            result = CreateIResFile(MakeResFile(mSpecs[i].mType), name, i, count, (StackString<32> **)names);
    }
    return count ? 0 : result;
}

int SeqResFile::Delete(const StringBuffer &name)
{
    int result = -250;
    bool deleted = false;
    for (int i = 0; mSpecs[i].mType; i++)
        result = DeleteIResFile(MakeResFile(mSpecs[i].mType), name, i);
    return deleted ? 0 : result;
}

// Opens each file of the sequence. A plain file does not take the behaviour types. 0 when any opened.
int SeqResFile::Open(const StringBuffer &name)
{
    int result = -250;
    ((iResFile *)this)->Close();
    int opened = 0;
    for (int i = 0; mSpecs[i].mType; i++) {
        iResFile *file = MakeResFile(mSpecs[i].mType);
        result = OpenIResFile(file, name, i, &opened);
        if (mSpecs[i].mType == 2) {
            AddProhibitedType(file, 0x42484156); // 'BHAV'
            AddProhibitedType(file, 0x504F5349); // 'POSI'
            AddProhibitedType(file, 0x54524545); // 'TREE'
            AddProhibitedType(file, 0x54505250); // 'TPRP'
        }
    }
    return opened ? 0 : result;
}

// The .xml file (the last that has the extension) does not take the picture types, and the .spf file
// takes only those.
int StdResFile::Open(const StringBuffer &name)
{
    int result = SeqResFile::Open(name);
    if (result)
        return result;
    iResFile *sprites = 0;
    iResFile *data = 0;
    for (int i = CountFiles() - 1; i >= 0; i--) {
        StackString<260> path;
        StackString<260> stem;
        StackString<260> extension;
        iResFile *file = GetFile(i);
        file->GetFileName(path);
        ExtractExtension(path, stem, extension);
        if (extension.compareNoCase(StackString<5>(".spf")) == 0)
            sprites = file;
        else if (extension.compareNoCase(StackString<5>(".xml")) == 0)
            data = file;
    }
    if (sprites && data) {
        AddProhibitedType(data, 0x53505223); // 'SPR#'
        AddProhibitedType(data, 0x44475250); // 'DGRP'
        AddProhibitedType(data, 0x50414C54); // 'PALT'
        AddProhibitedType(data, 0x424D505F); // 'BMP_'
        AddProhibitedType(data, 0x53505232); // 'SPR2'
        AddExclusiveType(sprites, 0x53505223);
        AddExclusiveType(sprites, 0x44475250);
        AddExclusiveType(sprites, 0x50414C54);
        AddExclusiveType(sprites, 0x424D505F);
        AddExclusiveType(sprites, 0x53505232);
    }
    return 0;
}
