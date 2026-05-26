#include "http/HttpServer.h"
#include "http/HttpRequest.h"
#include "http/HttpResponse.h"
#include "net/EventLoop.h"
#include "net/InetAddress.h"
#include "base/Logging.h"
#include "base/ProcessInfo.h"
#include <iostream>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

std::string docRoot;

std::string getMimeType(const std::string& path)
{
    auto dot = path.rfind('.');
    if (dot == std::string::npos) return "application/octet-stream";
    std::string ext = path.substr(dot);
    if (ext == ".html" || ext == ".htm") return "text/html";
    if (ext == ".css") return "text/css";
    if (ext == ".js") return "application/javascript";
    if (ext == ".json") return "application/json";
    if (ext == ".png") return "image/png";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    if (ext == ".gif") return "image/gif";
    if (ext == ".svg") return "image/svg+xml";
    if (ext == ".ico") return "image/x-icon";
    if (ext == ".txt") return "text/plain";
    if (ext == ".xml") return "text/xml";
    if (ext == ".pdf") return "application/pdf";
    if (ext == ".mp4") return "video/mp4";
    return "application/octet-stream";
}

void onRequest(const HttpRequest& req, HttpResponse* resp)
{
    std::cout << "Headers " << req.methodString() << " " << req.path() << std::endl;

    if (req.path() == "/")
    {
        resp->setStatusCode(HttpResponse::k200Ok);
        resp->setStatusMessage("OK");
        resp->setContentType("text/html");
        resp->addHeader("Server", "NetLib");
        resp->setBody("<html><head><title>NetLib HTTP Server</title></head>"
                      "<body><h1>Welcome to NetLib HTTP Server</h1>"
                      "<p>Static file serving at <code>/files/</code></p>"
                      "</body></html>");
        return;
    }

    std::string filePath = docRoot + req.path();

    std::string path = req.path();
    if (path.find("..") != std::string::npos)
    {
        resp->setStatusCode(HttpResponse::k403Forbidden);
        resp->setStatusMessage("Forbidden");
        resp->setBody("<html><body><h1>403 Forbidden</h1></body></html>");
        return;
    }

    struct stat fileStat;
    if (::stat(filePath.c_str(), &fileStat) < 0 || S_ISDIR(fileStat.st_mode))
    {
        std::string indexPath = filePath + "/index.html";
        if (::stat(indexPath.c_str(), &fileStat) < 0)
        {
            resp->setStatusCode(HttpResponse::k404NotFound);
            resp->setStatusMessage("Not Found");
            resp->setContentType("text/html");
            resp->setBody("<html><body><h1>404 Not Found</h1></body></html>");
            return;
        }
        else
        {
            filePath = indexPath;
        }
    }

    int fd = ::open(filePath.c_str(), O_RDONLY);
    if (fd < 0)
    {
        resp->setStatusCode(HttpResponse::k403Forbidden);
        resp->setStatusMessage("Forbidden");
        resp->setBody("<html><body><h1>403 Forbidden</h1></body></html>");
        return;
    }

    resp->setStatusCode(HttpResponse::k200Ok);
    resp->setStatusMessage("OK");
    resp->setContentType(getMimeType(filePath));
    resp->addHeader("Server", "NetLib");

    std::vector<char> content(fileStat.st_size);
    ssize_t n = ::read(fd, content.data(), content.size());
    ::close(fd);
    if (n > 0)
    {
        resp->setBody(std::string(content.data(), n));
    }
    else
    {
        resp->setStatusCode(HttpResponse::k500InternalServerError);
        resp->setStatusMessage("Internal Error");
    }
}

int main(int argc, char* argv[])
{
    int port = 8080;
    int numThreads = 4;
    docRoot = ".";

    if (argc > 1)
    {
        port = std::stoi(argv[1]);
    }
    if (argc > 2)
    {
        numThreads = std::stoi(argv[2]);
    }
    if (argc > 3)
    {
        docRoot = argv[3];
    }

    Logger::setLogLevel(Logger::DEBUG);

    ProcessInfo::printProcessInfo();

    LOG_INFO << "pid = " << getpid()
             << ", Server starting on port " << port
             << ", threads = " << numThreads
             << ", docRoot = " << docRoot;

    EventLoop loop;
    InetAddress listenAddr(port);
    HttpServer server(&loop, listenAddr, "HttpServer");

    server.setHttpCallback(onRequest);
    server.setThreadNum(numThreads);
    server.setIdleTimeout(8.0);
    server.start();

    LOG_INFO << "Server started, listening on " << listenAddr.toIpPort();

    loop.loop();

    return 0;
}
