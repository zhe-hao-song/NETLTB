# NetLib — 高性能 Reactor 网络库与 HTTP 服务器

> 从零实现的基于 **epoll (LT模式)** 的 **多线程主从 Reactor** 网络库，并在此基础上构建了支持 **HTTP/1.1 静态文件服务 + Keep-Alive 超时** 的 HTTP 服务器。

---

## 架构

```
┌──────────────────────────────────────────────────────┐
│                   HTTP Server Layer                   │
│   HTTP/1.1 状态机解析 · 静态文件服务 · 空闲超时剔除      │
├──────────────────────────────────────────────────────┤
│                    Network Library                    │
│  ┌──────────────┐  ┌──────────────┐  ┌─────────────┐ │
│  │  MainReactor │  │ SubReactor[] │  │  ThreadPool  │ │
│  │  (accept)    │──│  (IO + 业务)  │  │  (可选)      │ │
│  └──────────────┘  └──────────────┘  └─────────────┘ │
│  ┌──────────────┐  ┌──────────────┐  ┌─────────────┐ │
│  │   Buffer     │  │  TimerQueue  │  │  AsyncLog   │ │
│  │ (readv 粘包)  │  │ (timerfd)    │  │ (双缓冲)     │ │
│  └──────────────┘  └──────────────┘  └─────────────┘ │
├──────────────────────────────────────────────────────┤
│           epoll (LT) + nonblocking IO                 │
│           Linux Socket API (eventfd/timerfd)           │
│           C++11 (std::thread / std::mutex / lambda)   │
└──────────────────────────────────────────────────────┘
```

---

## 技术栈

| 层级 | 技术 |
|------|------|
| 语言 | **C++11** (std::thread / std::mutex / std::atomic / lambda / thread_local) |
| IO 模型 | **epoll (LT 水平触发)** + 非阻塞 Socket |
| 并发模型 | **主从 Reactor** + **one loop per thread** |
| 定时器 | **timerfd** + `std::set` 有序集合 |
| 日志 | **双缓冲异步日志** + 日志滚动 |
| HTTP | 状态机协议解析 / Keep-Alive 超时 / 路径穿越防护 |
| 零拷贝 | `readv` 分散读 / `sendfile` 文件发送 |
| 构建 | CMake + 三层静态库 (base / net / http) |

---

## 快速开始

### 环境要求

- Linux (epoll / eventfd / timerfd)
- CMake >= 3.10
- GCC >= 5 (支持 C++11)

### 编译

```bash
cd NetLib
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

### 运行

```bash
./http_server <端口> <线程数> <文档根目录>

# 示例
./http_server 8080 4 ../www
```

### 测试

```bash
# 浏览器访问
http://localhost:8080/
http://localhost:8080/test.txt
http://localhost:8080/api/data.json

# 命令行压测
wrk -t4 -c100 -d30s http://localhost:8080/test.txt
```

---

## 目录结构

```
NetLib/
├── CMakeLists.txt
├── server.cc                    # HTTP 服务器入口
├── www/                         # 测试静态文件
│   ├── index.html
│   ├── 404.html
│   ├── test.txt
│   ├── css/style.css
│   ├── js/app.js
│   ├── api/data.json
│   └── images/logo.svg
├── base/                        # 基础库 (C++11 纯标准库)
│   ├── noncopyable.h            #  禁用拷贝基类
│   ├── Types.h                  #  基础类型
│   ├── Atomic.h                 #  std::atomic 封装
│   ├── Mutex.h                  #  std::mutex + assertLocked
│   ├── Condition.h              #  std::condition_variable 封装
│   ├── CountDownLatch.h/cc      #  倒计时门闩
│   ├── CurrentThread.h/cc       #  thread_local 线程ID/名称/栈回溯
│   ├── Thread.h/cc              #  std::thread RAII 封装
│   ├── ThreadPool.h/cc          #  固定线程池 (阻塞队列)
│   ├── ProcessInfo.h/cc         #  进程信息 (PID/线程数/FD/CPU时间)
│   ├── Timestamp.h/cc           #  微秒级时间戳
│   ├── LogStream.h/cc           #  格式化日志流 (整数无 sprintf)
│   ├── Logging.h/cc             #  同步日志 (TRACE~FATAL)
│   ├── LogFile.h/cc             #  日志文件滚动
│   ├── AsyncLogging.h/cc        #  双缓冲异步日志
│   ├── Date.h/cc                #  日期工具
│   └── TimeZone.h/cc            #  时区工具
├── net/                         # 网络核心
│   ├── InetAddress.h/cc         #  IPv4/IPv6 地址封装
│   ├── SocketsOps.h/cc          #  Socket 系统调用封装
│   ├── Socket.h/cc              #  Socket RAII (NODELAY/REUSEADDR/SO_REUSEPORT)
│   ├── Buffer.h/cc              #  非连续缓冲区 (vector<char> + readv)
│   ├── Callbacks.h              #  回调 typedef
│   ├── Timer.h/cc               #  定时器 + TimerId
│   ├── TimerQueue.h/cc          #  timerfd + std::set 定时器队列
│   ├── Channel.h/cc             #  IO 事件分发器
│   ├── Poller.h/cc              #  Poller 抽象基类
│   ├── EpollPoller.h/cc         #  epoll (LT) 实现
│   ├── EventLoop.h/cc           #  事件循环 (one loop per thread)
│   ├── EventLoopThread.h/cc     #  事件循环线程
│   ├── EventLoopThreadPool.h/cc #  事件循环线程池 (轮询调度)
│   ├── Acceptor.h/cc            #  主 Reactor (accept)
│   ├── TcpConnection.h/cc       #  TCP 连接 (shared_from_this)
│   └── TcpServer.h/cc           #  TCP 服务器
└── http/                        # HTTP 层
    ├── HttpContext.h/cc          #  请求状态机解析器
    ├── HttpRequest.h/cc          #  请求封装
    ├── HttpResponse.h/cc         #  响应封装
    └── HttpServer.h/cc           #  HTTP 服务器 + Keep-Alive 超时
```

---

## 核心设计决策

| 决策 | 选择 | 原因 |
|------|------|------|
| epoll 触发模式 | **LT** | 不易丢事件，代码逻辑简单，适合 HTTP |
| 并发模型 | **主从 Reactor** | 主线程 accept 分发，子线程 IO+业务，无锁竞争 |
| 线程安全 | **one loop per thread** | 每个 EventLoop 独占一线程，无需对 Poller/Channel 加锁 |
| 跨线程唤醒 | **eventfd** | fd 可纳入 epoll，比 pipe 少一个 fd，比 condition_variable 更高效 |
| 定时器管理 | **1 个 timerfd + std::set** | 只需一个 fd 管理所有定时任务，减少 epoll 压力 |
| 日志架构 | **双缓冲 + 后端线程** | 前端无阻塞写内存缓冲，后端线程批量刷盘 |
| 缓冲区读 | **readv + 栈 extrabuf** | 优先读进预留空间，溢出用 64KB 栈缓冲，减少扩容 |
| 连接生命周期 | **shared_from_this + weak_ptr** | Channel 回调持有 weak_ptr，回调前 lock 防野指针 |
| 空闲连接剔除 | **timerfd 定时器** | 每个连接一个一次性定时器，收到新请求自动重置 |
| HTTP 解析 | **状态机 + 边收边解** | 不额外拷贝，支持不完整数据 |
| MIME 检测 | **后缀精确匹配** | rfind('.') + substr 取扩展名，避免路径中误匹配 |
| 变长数组 | **std::vector** | 避免 VLA，标准 C++ |

---

## HTTP 空闲超时

服务器默认 **8 秒** 空闲超时。连接建立或收到新请求时重置计时器，超时未收到新请求自动关闭连接。

```cpp
// 自定义超时时间
server.setIdleTimeout(30.0);  // 30 秒
server.setIdleTimeout(0.0);   // 禁用超时（不推荐）
```

---

## 压测参考

```bash
# 安装 wrk
sudo apt install wrk -y

# 压测
wrk -t4 -c100 -d30s http://localhost:8080/test.txt

# 预期 (仅供参考，视硬件而定)
# Requests/sec:  50000+
# Transfer/sec:  10MB+
```

---

## License

MIT
