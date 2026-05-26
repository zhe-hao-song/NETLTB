#ifndef NETLIB_BASE_CONDITION_H
#define NETLIB_BASE_CONDITION_H

#include "Mutex.h"
#include <condition_variable>
#include <chrono>

class Condition : noncopyable
{
public:
    explicit Condition(MutexLock& mutex)
        : mutex_(mutex)
    {
    }

    ~Condition() = default;

    void wait()
    {
        std::unique_lock<std::mutex> lock(mutex_.getMutex(), std::adopt_lock);
        cond_.wait(lock);
        lock.release();
    }

    bool waitForSeconds(double seconds)
    {
        std::unique_lock<std::mutex> lock(mutex_.getMutex(), std::adopt_lock);
        auto status = cond_.wait_for(lock,
            std::chrono::microseconds(static_cast<int64_t>(seconds * 1000000)));
        lock.release();
        return status == std::cv_status::timeout;
    }

    void notify()
    {
        cond_.notify_one();
    }

    void notifyAll()
    {
        cond_.notify_all();
    }

private:
    MutexLock& mutex_;
    std::condition_variable cond_;
};

#endif
