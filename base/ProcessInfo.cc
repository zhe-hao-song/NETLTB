#include "ProcessInfo.h"
#include "CurrentThread.h"
#include "Timestamp.h"
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <pwd.h>
#include <dirent.h>
#include <ctype.h>
#include <sys/resource.h>
#include <sys/times.h>
#include <algorithm>
#include <assert.h>

namespace ProcessInfo
{

pid_t pid()
{
    return ::getpid();
}

string pidString()
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", pid());
    return buf;
}

uid_t uid()
{
    return ::getuid();
}

string username()
{
    struct passwd pwd;
    struct passwd* result = NULL;
    char buf[8192];
    const char* name = "unknown";
    getpwuid_r(uid(), &pwd, buf, sizeof(buf), &result);
    if (result)
    {
        name = pwd.pw_name;
    }
    return name;
}

uid_t euid()
{
    return ::geteuid();
}

Timestamp startTime()
{
    return Timestamp::now();
}

int clockTicksPerSecond()
{
    return ::sysconf(_SC_CLK_TCK);
}

int pageSize()
{
    return ::sysconf(_SC_PAGE_SIZE);
}

bool isDebugBuild()
{
#ifdef NDEBUG
    return false;
#else
    return true;
#endif
}

string hostname()
{
    char buf[256];
    if (::gethostname(buf, sizeof(buf)) == 0)
    {
        buf[sizeof(buf) - 1] = '\0';
        return buf;
    }
    else
    {
        return "unknownhost";
    }
}

string procname()
{
    string name;
    char buf[256] = {0};
    snprintf(buf, sizeof(buf), "/proc/self/cmdline");
    FILE* fp = ::fopen(buf, "r");
    if (fp)
    {
        size_t n = ::fread(buf, 1, sizeof(buf) - 1, fp);
        if (n > 0)
        {
            name.assign(buf);
        }
        ::fclose(fp);
    }
    if (name.empty())
    {
        name = "unknown";
    }
    return name;
}

string procStatus()
{
    string result;
    char buf[512] = {0};
    snprintf(buf, sizeof(buf), "/proc/self/status");
    FILE* fp = ::fopen(buf, "r");
    if (fp)
    {
        while (::fgets(buf, sizeof(buf), fp))
        {
            result.append(buf);
        }
        ::fclose(fp);
    }
    return result;
}

int openedFiles()
{
    int result = 0;
    DIR* dp = ::opendir("/proc/self/fd");
    if (dp)
    {
        struct dirent* entry;
        while ((entry = ::readdir(dp)) != NULL)
        {
            if (::isdigit(entry->d_name[0]))
            {
                ++result;
            }
        }
        ::closedir(dp);
    }
    return result;
}

int maxOpenFiles()
{
    struct rlimit rl;
    if (::getrlimit(RLIMIT_NOFILE, &rl))
    {
        return openedFiles();
    }
    else
    {
        return static_cast<int>(rl.rlim_cur);
    }
}

CpuTime cpuTime()
{
    CpuTime t;
    struct tms tms;
    if (::times(&tms) >= 0)
    {
        const double hz = static_cast<double>(clockTicksPerSecond());
        t.userSeconds = static_cast<double>(tms.tms_utime) / hz;
        t.systemSeconds = static_cast<double>(tms.tms_stime) / hz;
    }
    return t;
}

int numThreads()
{
    int result = 0;
    char buf[256];
    snprintf(buf, sizeof(buf), "/proc/self/stat");
    FILE* fp = ::fopen(buf, "r");
    if (fp)
    {
        if (::fgets(buf, sizeof(buf), fp))
        {
            char* end = buf;
            for (int i = 0; i < 19; ++i)
            {
                end = ::strchr(end + 1, ' ');
            }
            if (end)
            {
                result = ::atoi(end + 1);
            }
        }
        ::fclose(fp);
    }
    return result;
}

std::vector<pid_t> threads()
{
    std::vector<pid_t> result;
    DIR* dp = ::opendir("/proc/self/task");
    if (dp)
    {
        struct dirent* entry;
        while ((entry = ::readdir(dp)) != NULL)
        {
            if (::isdigit(entry->d_name[0]))
            {
                result.push_back(::atoi(entry->d_name));
            }
        }
        ::closedir(dp);
    }
    return result;
}

void printProcessInfo()
{
    printf("=== Process Information ===\n");
    printf("PID: %d\n", pid());
    printf("UID: %d\n", uid());
    printf("EUID: %d\n", euid());
    printf("Username: %s\n", username().c_str());
    printf("Hostname: %s\n", hostname().c_str());
    printf("Procname: %s\n", procname().c_str());
    printf("Page size: %d\n", pageSize());
    printf("Opened files: %d/%d\n", openedFiles(), maxOpenFiles());
    printf("Num threads: %d\n", numThreads());
    printf("Debug build: %s\n", isDebugBuild() ? "yes" : "no");
    printf("=== Process Status ===\n");
    printf("%s", procStatus().c_str());
    printf("========================\n");
}

}
