#include "TimeZone.h"
#include <string.h>

struct TimeZone::Data
{
    int offset;
    char name[64];
};

TimeZone::TimeZone(int eastOfUtc)
    : data_(new Data)
{
    data_->offset = eastOfUtc;
    snprintf(data_->name, sizeof(data_->name), "UTC%+d", eastOfUtc / 3600);
}

string TimeZone::name() const
{
    return data_ ? data_->name : "UTC";
}

struct tm TimeZone::toLocalTime(time_t seconds) const
{
    struct tm gmt;
    ::gmtime_r(&seconds, &gmt);
    if (data_)
    {
        seconds += data_->offset;
    }
    struct tm local;
    ::gmtime_r(&seconds, &local);
    return local;
}
