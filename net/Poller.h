#ifndef NETLIB_NET_POLLER_H
#define NETLIB_NET_POLLER_H

#include "base/noncopyable.h"
#include "base/Timestamp.h"
#include <vector>
#include <map>

class Channel;
class EventLoop;

class Poller : noncopyable
{
public:
    typedef std::vector<Channel*> ChannelList;

    Poller(EventLoop* loop);
    virtual ~Poller();

    virtual Timestamp poll(int timeoutMs, ChannelList* activeChannels) = 0;
    virtual void updateChannel(Channel* channel) = 0;
    virtual void removeChannel(Channel* channel) = 0;
    virtual bool hasChannel(Channel* channel) const;

    static Poller* newDefaultPoller(EventLoop* loop);

    EventLoop* ownerLoop() const { return ownerLoop_; }
    void assertInLoopThread() const;

protected:
    typedef std::map<int, Channel*> ChannelMap;
    ChannelMap channels_;

private:
    EventLoop* ownerLoop_;
};

#endif
