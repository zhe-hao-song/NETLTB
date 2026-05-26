#ifndef NETLIB_BASE_MUTEX_H
#define NETLIB_BASE_MUTEX_H

#include "noncopyable.h"
#include "CurrentThread.h"
#include <mutex>
#include <thread>
#include <sys/types.h>
#include <assert.h>

class MutexLock : noncopyable
{
public:
    MutexLock() : holder_(0) {}

    ~MutexLock()
    {
        assert(holder_ == 0);
    }

    bool isLockedByThisThread() const
    {
        return holder_ == CurrentThread::tid();
    }

    void assertLocked() const
    {
        assert(isLockedByThisThread());
    }

    void lock()
    {
        mutex_.lock();
        assignHolder();
    }

    void unlock()
    {
        unassignHolder();
        mutex_.unlock();
    }

    bool try_lock()
    {
        if (mutex_.try_lock())
        {
            assignHolder();
            return true;
        }
        return false;
    }

    std::mutex& getMutex() { return mutex_; }

private:
    friend class Condition;

    void unassignHolder()
    {
        holder_ = 0;
    }

    void assignHolder()
    {
        holder_ = CurrentThread::tid();
    }

    std::mutex mutex_;
    pid_t holder_;
};

class MutexLockGuard : noncopyable
{
public:
    explicit MutexLockGuard(MutexLock& mutex)
        : mutex_(mutex)
    {
        mutex_.lock();
    }

    ~MutexLockGuard()
    {
        mutex_.unlock();
    }

private:
    MutexLock& mutex_;
};

#define MutexLockGuard(x) static_assert(false, "missing mutex guard var name")

#endif
