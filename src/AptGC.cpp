#include "AptGC.h"
#include "_Apt.h"
#include "AptBoolean.h"
#include "AptFloat.h"
#include "AptInteger.h"
#include "StringPool.h"
#include "Apt.h"

void AptGC::Initialize()
{
}

void AptGC::sReferenceRegistrationCb(const AptValue *owner, AptValue *value, const char *name)
{
    if (!value->getGCMark()) {
        value->setGCMark(true);
        value->RegisterReferences();
    }
}

void AptGC::CleanUnreachable()
{
    gpValuesToRelease->ReleaseValues();
    AptValue *value = gpGCPoolManager->GetFirstAptValue();
    void (*callback)(const AptValue *, AptValue *, const char *) = AptValue::sReferenceRegistrationCb;
    AptValue::sReferenceRegistrationCb = sReferenceRegistrationCb;
    while (value) {
        if (value->getGCRoot() && !value->getGCMark()) {
            if (!value->getGCMark()) {
                value->setGCMark(true);
                value->RegisterReferences();
            }
        }
        value = gpGCPoolManager->GetNextAptValue(value);
    }
    AptRegisterGlobalReferences();
    AptValue::sReferenceRegistrationCb = callback;

    value = gpGCPoolManager->GetFirstAptValue();
    bool suspend = AptValue::sbSuspendRefcountDeletions;
    AptValue::sbSuspendRefcountDeletions = true;
    while (value) {
        if (!value->getGCMark()) {
            value->PreDestroy();
            value->DestroyGCPointers();
        }
        value = gpGCPoolManager->GetNextAptValue(value);
    }
    AptValue::sbSuspendRefcountDeletions = suspend;

    value = gpGCPoolManager->GetFirstAptValue();
    while (value) {
        if (!value->getGCMark()) {
            value->DeleteThis();
            value = gpGCPoolManager->GetNextAptValue(value);
        } else {
            value->setGCMark(false);
            value = gpGCPoolManager->GetNextAptValue(value);
        }
    }
    gpValuesToRelease->ReleaseValues();
    AptBoolean::ClearPool();
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
}

void AptGC::CleanAll()
{
    gpValuesToRelease->ReleaseValues();
    AptValue *value = gpGCPoolManager->GetFirstAptValue();
    bool suspend = AptValue::sbSuspendRefcountDeletions;
    AptValue::sbSuspendRefcountDeletions = true;
    while (value) {
        value->PreDestroy();
        value->DestroyGCPointers();
        value = gpGCPoolManager->GetNextAptValue(value);
    }
    AptValue::sbSuspendRefcountDeletions = suspend;
    gpValuesToRelease->ReleaseValues();

    value = gpGCPoolManager->GetFirstAptValue();
    while (value) {
        value->DeleteThis();
        value = gpGCPoolManager->GetNextAptValue(value);
    }
    gpValuesToRelease->ReleaseValues();
    AptBoolean::ClearPool();
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
}
