#ifndef NETLIB_NET_EVENTLOOPTHREAD_H
#define NETLIB_NET_EVENTLOOPTHREAD_H

#include "base/noncopyable.h"
#include "base/Mutex.h"
#include "base/Condition.h"
#include "base/Thread.h"
#include <functional>

class EventLoop;

class EventLoopThread : noncopyable
{
public:
    typedef std::function<void(EventLoop*)> ThreadInitCallback;

    EventLoopThread(const ThreadInitCallback& cb = ThreadInitCallback(),
                    const std::string& name = std::string());
    ~EventLoopThread();
    EventLoop* startLoop();

private:
    void threadFunc();

    EventLoop* loop_;
    bool exiting_;
    Thread thread_;
    MutexLock mutex_;
    Condition cond_;
    ThreadInitCallback callback_;
};

#endif
