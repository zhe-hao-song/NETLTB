#include "HttpServer.h"
#include "HttpContext.h"
#include "HttpRequest.h"
#include "HttpResponse.h"
#include "net/TcpConnection.h"
#include "net/EventLoop.h"
#include "net/Buffer.h"
#include "base/Logging.h"
#include <memory>

namespace
{

struct ConnectionContext
{
    std::shared_ptr<HttpContext> httpContext;
    TimerId idleTimerId;
    EventLoop* idleTimerLoop = nullptr;

    explicit ConnectionContext(std::shared_ptr<HttpContext> ctx)
        : httpContext(std::move(ctx))
    {
    }
};

}

HttpServer::HttpServer(EventLoop* loop,
                       const InetAddress& listenAddr,
                       const std::string& name)
    : server_(loop, listenAddr, name)
{
    server_.setConnectionCallback(
        std::bind(&HttpServer::onConnection, this, std::placeholders::_1));
    server_.setMessageCallback(
        std::bind(&HttpServer::onMessage, this, std::placeholders::_1,
                  std::placeholders::_2, std::placeholders::_3));
}

void HttpServer::start()
{
    LOG_INFO << "HttpServer[" << server_.name()
             << "] starts listening on " << server_.ipPort()
             << " idleTimeout=" << idleSeconds_ << "s";
    server_.start();
}

void HttpServer::onConnection(const TcpConnectionPtr& conn)
{
    if (conn->connected())
    {
        auto httpCtx = std::make_shared<HttpContext>();
        auto connCtx = std::make_shared<ConnectionContext>(httpCtx);
        conn->setContext(connCtx);
        resetIdleTimer(conn);
    }
}

void HttpServer::onMessage(const TcpConnectionPtr& conn,
                            Buffer* buf,
                            Timestamp receiveTime)
{
    auto connCtx = conn->getContext<ConnectionContext>();
    if (!connCtx)
    {
        conn->shutdown();
        return;
    }

    auto& context = connCtx->httpContext;
    if (!context->parseRequest(buf))
    {
        conn->send("HTTP/1.1 400 Bad Request\r\n\r\n");
        conn->shutdown();
        return;
    }

    if (context->gotAll())
    {
        HttpRequest request;
        request.setMethod(static_cast<HttpRequest::Method>(context->method()));
        request.setVersion(static_cast<HttpRequest::Version>(context->version()));
        request.setPath(context->path());
        request.setQuery(context->query());
        request.setBody(context->body());
        for (const auto& h : context->headers())
        {
            request.addHeader(h.first, h.second);
        }
        request.setReceiveTime(receiveTime);

        onRequest(conn, request);

        if (!conn->connected())
        {
            return;
        }

        context->reset();
        resetIdleTimer(conn);
    }
}

void HttpServer::onRequest(const TcpConnectionPtr& conn, const HttpRequest& req)
{
    const std::string& connection = req.getHeader("Connection");
    bool close = connection == "close" ||
        (req.version() == HttpRequest::kHttp10 && connection != "Keep-Alive");
    HttpResponse response(close);
    httpCallback_(req, &response);

    Buffer buf;
    response.appendToBuffer(&buf);
    conn->send(&buf);

    if (response.closeConnection())
    {
        cancelIdleTimer(conn);
        conn->shutdown();
    }
}

void HttpServer::resetIdleTimer(const TcpConnectionPtr& conn)
{
    EventLoop* loop = conn->getLoop();

    auto connCtx = conn->getContext<ConnectionContext>();
    if (!connCtx) return;

    if (connCtx->idleTimerLoop)
    {
        connCtx->idleTimerLoop->cancel(connCtx->idleTimerId);
        connCtx->idleTimerId = TimerId();
        connCtx->idleTimerLoop = nullptr;
    }

    if (idleSeconds_ <= 0.0) return;

    std::weak_ptr<TcpConnection> weakConn = conn;
    connCtx->idleTimerId = loop->runAfter(idleSeconds_, [weakConn]() {
        auto conn = weakConn.lock();
        if (conn)
        {
            LOG_INFO << "Idle timeout, closing connection " << conn->name();
            conn->shutdown();
        }
    });
    connCtx->idleTimerLoop = loop;
}

void HttpServer::cancelIdleTimer(const TcpConnectionPtr& conn)
{
    auto connCtx = conn->getContext<ConnectionContext>();
    if (!connCtx) return;

    if (connCtx->idleTimerLoop)
    {
        connCtx->idleTimerLoop->cancel(connCtx->idleTimerId);
        connCtx->idleTimerId = TimerId();
        connCtx->idleTimerLoop = nullptr;
    }
}
