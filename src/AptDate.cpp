// The string value's inline functions come before EAStringC's inline bodies and after AptValue's.
#define EASTRINGC_DEFER_INLINES
#include "AptMembersIndex.h"
#include "AptActionInterpreter.h"
#include "AptDate.h"
#include "_Apt.h"
#include "AptString.h"
#undef EASTRINGC_DEFER_INLINES
#include "EAStringC.h"
#include "AptInteger.h"

extern "C" int abs(int value);

int AptDate::dateIsYearLeap(int year)
{
    int leap = 0;
    if (year % 4 == 0) {
        if (year % 100)
            leap = 1;
        else
            leap = year % 400 == 0;
    }
    return leap;
}

int AptDate::dateGetNumDaysInMonth(int month, int year)
{
    int days = 31;
    switch (month) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 7:
    case 9:
    case 11:
        days = 31;
        break;
    case 1:
        days = dateIsYearLeap(year) ? 29 : 28;
        break;
    case 3:
    case 5:
    case 8:
    case 10:
        days = 30;
        break;
    }
    return days;
}

void AptDate::setDates(AptSysClock *from, AptSysClock *to, int offset)
{
    to->mYear = from->mYear;
    to->mMonth = from->mMonth;
    to->mDay = from->mDay;
    to->mHours = from->mHours - offset;
    if (from->mHours - offset > 23) {
        to->mHours = to->mHours % 24;
        if (dateGetNumDaysInMonth(to->mMonth, to->mYear) < ++to->mDay) {
            to->mDay = 1;
            to->mMonth++;
            if (to->mMonth > 11) {
                to->mMonth = 0;
                to->mYear++;
            }
        }
    } else if (from->mHours - offset < 0) {
        to->mHours = 24 - offset;
        to->mDay--;
        if (to->mDay < 1) {
            to->mMonth--;
            if (to->mMonth < 0) {
                to->mMonth = 11;
                to->mYear--;
            }
            to->mDay = dateGetNumDaysInMonth(to->mMonth, to->mYear);
        }
    }
    to->mMinutes = from->mMinutes;
    to->mSeconds = from->mSeconds;
    to->mMilliseconds = from->mMilliseconds;
}

AptValue *AptDate::sMethod_getDate(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mDay);
}

AptValue *AptDate::sMethod_getDay(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->getDayOfWeek(self->c_date()->mLocal.mYear, self->c_date()->mLocal.mMonth,
                                                           self->c_date()->mLocal.mDay));
}

AptValue *AptDate::sMethod_getFullYear(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mYear);
}

AptValue *AptDate::sMethod_getHours(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mHours);
}

AptValue *AptDate::sMethod_getMilliseconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mMilliseconds);
}

AptValue *AptDate::sMethod_getMinutes(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mMinutes);
}

AptValue *AptDate::sMethod_getMonth(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mMonth);
}

AptValue *AptDate::sMethod_getSeconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mSeconds);
}

// Neither build knows the time in milliseconds.
AptValue *AptDate::sMethod_getTime(AptValue *self, int count)
{
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_getTimezoneOffset(AptValue *self, int count)
{
    return AptInteger::Create(abs(self->c_date()->mTimezoneOffset) * 60);
}

AptValue *AptDate::sMethod_getUTCDate(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mDay);
}

AptValue *AptDate::sMethod_getUTCDay(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->getDayOfWeek(self->c_date()->mUTC.mYear, self->c_date()->mUTC.mMonth,
                                                           self->c_date()->mUTC.mDay));
}

AptValue *AptDate::sMethod_getUTCFullYear(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mYear);
}

AptValue *AptDate::sMethod_getUTCHours(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mHours);
}

AptValue *AptDate::sMethod_getUTCMilliseconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mMilliseconds);
}

AptValue *AptDate::sMethod_getUTCMinutes(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mMinutes);
}

AptValue *AptDate::sMethod_getUTCMonth(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mMonth);
}

AptValue *AptDate::sMethod_getUTCSeconds(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mUTC.mSeconds);
}

AptValue *AptDate::sMethod_getYear(AptValue *self, int count)
{
    return AptInteger::Create(self->c_date()->mLocal.mYear - 1900);
}

AptValue *AptDate::sMethod_setDate(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mDay = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setFullYear(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mYear = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count > 1)
        self->c_date()->mLocal.mMonth = gAptActionInterpreter.stackAt(1)->toInteger();
    if (count > 2)
        self->c_date()->mLocal.mDay = gAptActionInterpreter.stackAt(2)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setHours(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mHours = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setMilliseconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mMilliseconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setMinutes(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mMinutes = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setMonth(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mMonth = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setSeconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mSeconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setTime(AptValue *self, int count)
{
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCDate(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mDay = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCFullYear(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mYear = gAptActionInterpreter.stackAt(0)->toInteger();
    if (count > 1)
        self->c_date()->mUTC.mMonth = gAptActionInterpreter.stackAt(1)->toInteger();
    if (count > 2)
        self->c_date()->mUTC.mDay = gAptActionInterpreter.stackAt(2)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCHours(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mHours = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCMilliseconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mMilliseconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCMinutes(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mMinutes = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCMonth(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mMonth = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setUTCSeconds(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mUTC.mSeconds = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mUTC, &self->c_date()->mLocal, -self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_setYear(AptValue *self, int count)
{
    if (count < 1)
        return gpUndefinedValue;
    self->c_date()->mLocal.mYear = gAptActionInterpreter.stackAt(0)->toInteger();
    self->c_date()->setDates(&self->c_date()->mLocal, &self->c_date()->mUTC, self->c_date()->mTimezoneOffset);
    return AptInteger::Create(0);
}

AptValue *AptDate::sMethod_toString(AptValue *self, int count)
{
    AptString *string = AptString::Create();
    EAStringC text;
    self->c_date()->toString(text);
    string->cpy(text.GetBuffer());
    return string;
}

AptValue *AptDate::sMethod_UTC(AptValue *self, int count)
{
    return gpUndefinedValue;
}

inline unsigned int DateMembersIndex::hash(const char *text, unsigned int length)
{
    AptLetterValues values = sLetterValues;
    return length + values.mValue[(unsigned char)text[length - 1]] + values.mValue[(unsigned char)text[0]];
}

const AptMemberName *DateMembersIndex::in_word_set(const char *text, unsigned int length)
{
    if (length <= 18 && length >= 3) {
        int key = hash(text, length);
        if (key <= 57 && key >= 0) {
            int index = sLookup[key];
            if (index >= 0) {
                const char *name = sNames[index].mName;
                if (*text == *name && !strcmp(text + 1, name + 1))
                    return &sNames[index];
            } else if (index < -37) {
                // Several names share this hash: sLookup has where they start and how many.
                int offset = -1 - 37 - index;
                const AptMemberName *entry = &sNames[37 + sLookup[offset]];
                const AptMemberName *end = entry + -sLookup[offset + 1];
                while (entry < end) {
                    const char *name = entry->mName;
                    if (*text == *name && !strcmp(text + 1, name + 1))
                        return entry;
                    entry++;
                }
            }
        }
    }
    return 0;
}
