#ifndef NETLIB_BASE_PROCESSINFO_H
#define NETLIB_BASE_PROCESSINFO_H

#include "Types.h"
#include "Timestamp.h"
#include <vector>
#include <sys/types.h>

namespace ProcessInfo
{
    pid_t pid();
    string pidString();
    uid_t uid();
    string username();
    uid_t euid();
    Timestamp startTime();
    int clockTicksPerSecond();
    int pageSize();
    bool isDebugBuild();

    string hostname();
    string procname();
    string procStatus();

    int openedFiles();
    int maxOpenFiles();

    struct CpuTime
    {
        double userSeconds;
        double systemSeconds;
        CpuTime() : userSeconds(0.0), systemSeconds(0.0) {}
        double total() const { return userSeconds + systemSeconds; }
    };

    CpuTime cpuTime();

    int numThreads();
    std::vector<pid_t> threads();

    void printProcessInfo();
}

#endif
