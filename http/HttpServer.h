#ifndef NETLIB_HTTP_HTTPSERVER_H
#define NETLIB_HTTP_HTTPSERVER_H

#include "base/noncopyable.h"
#include "net/TcpServer.h"
#include "net/Timer.h"
#include "HttpRequest.h"
#include "HttpResponse.h"
#include <functional>
#include <memory>

class HttpContext;

class HttpServer : noncopyable
{
public:
    typedef std::function<void(const HttpRequest&, HttpResponse*)> HttpCallback;

    HttpServer(EventLoop* loop,
               const InetAddress& listenAddr,
               const std::string& name);

    EventLoop* getLoop() const { return server_.getLoop(); }

    void setHttpCallback(const HttpCallback& cb) { httpCallback_ = cb; }
    void setThreadNum(int numThreads) { server_.setThreadNum(numThreads); }
    void setIdleTimeout(double seconds) { idleSeconds_ = seconds; }
    void start();

private:
    void onConnection(const TcpConnectionPtr& conn);
    void onMessage(const TcpConnectionPtr& conn,
                   Buffer* buf,
                   Timestamp receiveTime);
    void onRequest(const TcpConnectionPtr&, const HttpRequest&);

    void resetIdleTimer(const TcpConnectionPtr& conn);
    void cancelIdleTimer(const TcpConnectionPtr& conn);

    TcpServer server_;
    HttpCallback httpCallback_;
    double idleSeconds_ = 8.0;
};

#endif
