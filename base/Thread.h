#ifndef NETLIB_BASE_THREAD_H
#define NETLIB_BASE_THREAD_H

#include "noncopyable.h"
#include "Atomic.h"
#include "CountDownLatch.h"
#include "CurrentThread.h"
#include "Types.h"
#include <functional>
#include <memory>
#include <thread>
#include <string>
#include <sys/prctl.h>

class Thread : noncopyable
{
public:
    typedef std::function<void()> ThreadFunc;

    explicit Thread(ThreadFunc func, const std::string& name = std::string());
    ~Thread();

    void start();
    void join();

    bool started() const { return started_; }
    pid_t tid() const { return tid_; }
    const std::string& name() const { return name_; }

    static int numCreated() { return numCreated_.get(); }

private:
    void setDefaultName();

    bool started_;
    bool joined_;
    std::unique_ptr<std::thread> thread_;
    pid_t tid_;
    ThreadFunc func_;
    std::string name_;
    CountDownLatch latch_;

    static AtomicInt32 numCreated_;
};

namespace CurrentThread
{
    extern thread_local const char* t_threadName;
}

#endif
