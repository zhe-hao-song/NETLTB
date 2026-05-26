#ifndef NETLIB_NET_TIMER_H
#define NETLIB_NET_TIMER_H

#include "base/noncopyable.h"
#include "base/Timestamp.h"
#include "base/Atomic.h"
#include <functional>

typedef std::function<void()> TimerCallback;

class Timer : noncopyable
{
public:
    Timer(TimerCallback cb, Timestamp when, double interval)
        : callback_(std::move(cb)),
          expiration_(when),
          interval_(interval),
          repeat_(interval > 0.0),
          sequence_(s_numCreated_.incrementAndGet())
    {
    }

    void run() const
    {
        callback_();
    }

    Timestamp expiration() const { return expiration_; }
    bool repeat() const { return repeat_; }
    int64_t sequence() const { return sequence_; }
    double interval() const { return interval_; }

    void restart(Timestamp now);

    static int64_t numCreated() { return s_numCreated_.get(); }

private:
    const TimerCallback callback_;
    Timestamp expiration_;
    const double interval_;
    const bool repeat_;
    const int64_t sequence_;

    static AtomicInt64 s_numCreated_;
};

class TimerId
{
public:
    TimerId() : timer_(NULL), sequence_(0) {}
    TimerId(Timer* timer, int64_t seq)
        : timer_(timer),
          sequence_(seq)
    {
    }

    Timer* timer() const { return timer_; }
    int64_t sequence() const { return sequence_; }

private:
    Timer* timer_;
    int64_t sequence_;
};

#endif
