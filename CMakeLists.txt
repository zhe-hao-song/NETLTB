cmake_minimum_required(VERSION 3.10)
project(NetLib VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)

include_directories(${CMAKE_SOURCE_DIR})

set(BASE_SOURCES
    base/Timestamp.cc
    base/Thread.cc
    base/CurrentThread.cc
    base/CountDownLatch.cc
    base/ThreadPool.cc
    base/ProcessInfo.cc
    base/LogStream.cc
    base/Logging.cc
    base/LogFile.cc
    base/AsyncLogging.cc
    base/Date.cc
    base/TimeZone.cc
)

set(NET_SOURCES
    net/Channel.cc
    net/Poller.cc
    net/EpollPoller.cc
    net/EventLoop.cc
    net/EventLoopThread.cc
    net/EventLoopThreadPool.cc
    net/Socket.cc
    net/Acceptor.cc
    net/TcpConnection.cc
    net/TcpServer.cc
    net/Buffer.cc
    net/Timer.cc
    net/TimerQueue.cc
    net/InetAddress.cc
    net/SocketsOps.cc
)

set(HTTP_SOURCES
    http/HttpContext.cc
    http/HttpRequest.cc
    http/HttpResponse.cc
    http/HttpServer.cc
)

add_library(netlib_base STATIC ${BASE_SOURCES})
add_library(netlib_net STATIC ${NET_SOURCES})
add_library(netlib_http STATIC ${HTTP_SOURCES})

target_link_libraries(netlib_net netlib_base ${CMAKE_THREAD_LIBS_INIT})
target_link_libraries(netlib_http netlib_net netlib_base)

add_executable(http_server server.cc)
target_link_libraries(http_server netlib_http netlib_net netlib_base ${CMAKE_THREAD_LIBS_INIT})

set(CMAKE_BUILD_TYPE Release)
