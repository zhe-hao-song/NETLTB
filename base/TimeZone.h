#ifndef NETLIB_BASE_TIMEZONE_H
#define NETLIB_BASE_TIMEZONE_H

#include "Types.h"
#include <time.h>

class TimeZone
{
public:
    explicit TimeZone(int eastOfUtc);
    TimeZone() : data_(nullptr) {}
    string name() const;
    struct tm toLocalTime(time_t seconds) const;

private:
    struct Data;
    std::shared_ptr<Data> data_;
};

#endif
