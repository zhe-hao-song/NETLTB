#include "CurrentThread.h"
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/prctl.h>
#include <stdio.h>
#include <execinfo.h>
#include <cxxabi.h>
#include <stdlib.h>
#include <time.h>

namespace CurrentThread
{
    thread_local int t_cachedTid = 0;
    thread_local char t_tidString[32];
    thread_local int t_tidStringLength = 6;
    thread_local const char* t_threadName = "unknown";

    static_assert(std::is_same<int, pid_t>::value, "pid_t should be int");

    void cacheTid()
    {
        if (t_cachedTid == 0)
        {
            t_cachedTid = static_cast<pid_t>(::syscall(SYS_gettid));
            t_tidStringLength =
                snprintf(t_tidString, sizeof(t_tidString), "%5d ", t_cachedTid);
        }
    }

    bool isMainThread()
    {
        return tid() == ::getpid();
    }

    void sleepUsec(int64_t usec)
    {
        struct timespec ts = {0, 0};
        ts.tv_sec = static_cast<time_t>(usec / (1000 * 1000));
        ts.tv_nsec = static_cast<long>(usec % (1000 * 1000)) * 1000;
        ::nanosleep(&ts, NULL);
    }

    string stackTrace(bool demangle)
    {
        string stack;
        const int max_frames = 200;
        void* frame[max_frames];
        int nptrs = ::backtrace(frame, max_frames);
        char** strings = ::backtrace_symbols(frame, nptrs);
        if (strings)
        {
            size_t len = 256;
            char* demangled = demangle ? static_cast<char*>(::malloc(len)) : nullptr;
            for (int i = 1; i < nptrs; ++i)
            {
                if (demangle)
                {
                    char* left_par = nullptr;
                    char* plus = nullptr;
                    for (char* p = strings[i]; *p; ++p)
                    {
                        if (*p == '(')
                            left_par = p;
                        else if (*p == '+')
                            plus = p;
                    }

                    if (left_par && plus)
                    {
                        *plus = '\0';
                        int status = 0;
                        char* ret = abi::__cxa_demangle(left_par + 1, demangled, &len, &status);
                        *plus = '+';
                        if (status == 0)
                        {
                            demangled = ret;
                            stack.append(strings[i], left_par + 1);
                            stack.append(demangled);
                            stack.append(plus);
                            stack.push_back('\n');
                            continue;
                        }
                    }
                }
                stack.append(strings[i]);
                stack.push_back('\n');
            }
            free(demangled);
            free(strings);
        }
        return stack;
    }
}
