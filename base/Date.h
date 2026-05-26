#ifndef NETLIB_BASE_DATE_H
#define NETLIB_BASE_DATE_H

#include "Types.h"

class Date
{
public:
    struct YearMonthDay
    {
        int year;
        int month;
        int day;
    };

    Date() : julianDayNumber_(0) {}
    explicit Date(int julianDayNum) : julianDayNumber_(julianDayNum) {}
    explicit Date(int year, int month, int day);
    explicit Date(const struct tm&);

    void swap(Date& that) { std::swap(julianDayNumber_, that.julianDayNumber_); }

    bool valid() const { return julianDayNumber_ > 0; }

    string toIsoString() const;

    struct YearMonthDay yearMonthDay() const;

    int year() const { return yearMonthDay().year; }
    int month() const { return yearMonthDay().month; }
    int day() const { return yearMonthDay().day; }

    int weekDay() const;

    int julianDayNumber() const { return julianDayNumber_; }

private:
    int julianDayNumber_;
};

inline bool operator<(Date x, Date y)
{
    return x.julianDayNumber() < y.julianDayNumber();
}

inline bool operator==(Date x, Date y)
{
    return x.julianDayNumber() == y.julianDayNumber();
}

#endif
