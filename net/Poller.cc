#include "Poller.h"
#include "Channel.h"
#include "EpollPoller.h"
#include "EventLoop.h"

Poller::Poller(EventLoop* loop)
    : ownerLoop_(loop)
{
}

Poller::~Poller() = default;

void Poller::assertInLoopThread() const
{
    ownerLoop_->assertInLoopThread();
}

bool Poller::hasChannel(Channel* channel) const
{
    assertInLoopThread();
    ChannelMap::const_iterator it = channels_.find(channel->fd());
    return it != channels_.end() && it->second == channel;
}

Poller* Poller::newDefaultPoller(EventLoop* loop)
{
    return new EpollPoller(loop);
}
