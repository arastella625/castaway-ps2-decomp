#include "game/simulator/core2/RelMatrixImpl.h"

#include "common/ReconBuffer.h"

RelMatrix *RelMatrix::CreateInstance()
{
    return new RelMatrixImpl;
}

void RelMatrix::DestroyInstance(RelMatrix *matrix)
{
    delete matrix;
}

int RelMatrixImpl::Init()
{
    return 1;
}

int RelMatrixImpl::CountKeys()
{
    return mArrays.size();
}

int RelMatrixImpl::GetNthKey(int n)
{
    if (n >= 0 && (u32)n < mArrays.size())
        return mArrays[n]->mKey;
    return 0;
}

RelArray **RelMatrixImpl::FindArray(int key)
{
    RelArray **it = mArrays.begin();
    while (it != mArrays.end() && (*it)->mKey != key)
        ++it;
    return it;
}

int RelMatrixImpl::GetArraySize(int key)
{
    RelArray **it = FindArray(key);
    if (it != mArrays.end())
        return (*it)->mValues.size();
    return 0;
}

// BUG: no test for a missing key: it reads the array pointer one past the end.
int RelMatrixImpl::GetValue(int key, int index)
{
    return (*FindArrayInline(key))->mValues[index];
}

void ResetRelMatrixStats()
{
    numMatricies = 0;
    numKeys = 0;
    numEntries = 0;
}

// Wii: a function-static bool, firstRun (a word on PS2, starting at 1). A named global here,
// declared only, so the rebuild links the game's copy.
extern int firstRun; // 0x4923CC

void LogRelMatrixStats()
{
    if (firstRun)
        firstRun = 0;
}

void RelArray::DoStream(ReconBuffer *buffer, int version)
{
    if (version >= 1)
        buffer->Recon32(&mKey, 1);
    DoContainerStream(*this, mValues.begin(), buffer, version);
}

RelMatrixImpl::~RelMatrixImpl()
{
    Clear();
}

// Gives the other matrix a row of the same size for each key, then copies the values.
void RelMatrixImpl::CopyTo(RelMatrix &other)
{
    for (RelArray **it = mArrays.begin(); it != mArrays.end(); ++it) {
        RelArray *array = *it;
        int size = array->mValues.size();
        other.SetArraySize(array->mKey, size);
        for (int i = 0; i < size; i++)
            other.SetValue(array->mKey, i, array->mValues[i]);
    }
}

// A new, empty row for the key, at the end.
void RelMatrixImpl::CreateNewArray(int key)
{
    mArrays.push_back(new RelArray(key));
}

// Creates the row when the key has none; a new value is 0.
void RelMatrixImpl::SetArraySize(int key, int size)
{
    RelArray **it = FindArray(key);
    if (it == mArrays.end()) {
        CreateNewArray(key);
        it = FindArray(key);
    }
    if (it == mArrays.end())
        return;
    eastl::vector<RelInt, eastl::allocator> &values = (*it)->mValues;
    if (values.size() < (unsigned int)size) {
        RelInt zero(0);
        values.DoInsertValues(values.end(), size - values.size(), zero);
    } else if (values.size() > (unsigned int)size) {
        int excess = values.size() - size;
        values.erase(values.end() - excess, values.end());
    }
}

void RelMatrixImpl::RemoveArray(int key)
{
    for (RelArray **it = mArrays.begin(); it != mArrays.end(); ++it) {
        if ((*it)->mKey == key) {
            delete *it;
            mArrays.erase(it);
            return;
        }
    }
}

void RelMatrixImpl::Clear()
{
    while (mArrays.begin() != mArrays.end()) {
        RelArray *array = mArrays.end()[-1];
        mArrays.erase(mArrays.end() - 1);
        delete array;
    }
}

// Grows the row to hold the index first.
void RelMatrixImpl::SetValue(int key, int index, int value)
{
    RelArray **it = FindArrayInline(key);
    if (it == mArrays.end() || (unsigned int)index >= (*it)->mValues.size()) {
        SetArraySize(key, index + 1);
        it = FindArrayInline(key);
    }
    if (it && *it && index < (int)(*it)->mValues.size() && (*it)->mValues[index] != value)
        (*it)->mValues[index] = value;
}

// A count of -1 stands for the later format, a vector of pointers.
void RelMatrixImpl::DoStream(ReconBuffer *buffer, int version)
{
    numMatricies++;
    numKeys += CountKeys();
    for (int i = 0; i < CountKeys(); i++)
        numEntries += GetArraySize(GetNthKey(i));
    int count = -1;
    buffer->Recon32(&count, 1);
    if (!buffer->IsReading() && version < 0x54) {
        int zero = 0;
        buffer->Recon32(&zero, 1);
    }
    if (count < 0) {
        if (buffer->IsReading() && version > 0x4e && version < 0x54) {
            int unused;
            buffer->Recon32(&unused, 1);
        }
        DoPtrVectorStream(mArrays, buffer, version);
    } else {
        Clear();
        int number = count;
        for (int i = 0; i < number; i++) {
            RelArray *array = new RelArray;
            array->DoStream(buffer, version);
            mArrays.push_back(array);
        }
    }
}
