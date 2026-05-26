#include "LogFile.h"
#include "ProcessInfo.h"
#include <stdio.h>
#include <time.h>
#include <assert.h>

class LogFile::File
{
public:
    explicit File(const string& filename)
        : fp_(::fopen(filename.c_str(), "ae")),
          writtenBytes_(0)
    {
        ::setbuffer(fp_, buffer_, sizeof(buffer_));
    }

    ~File()
    {
        ::fclose(fp_);
    }

    void append(const char* logline, size_t len)
    {
        size_t written = 0;
        while (written != len)
        {
            size_t remain = len - written;
            size_t n = write(logline + written, remain);
            if (n != remain)
            {
                int err = ferror(fp_);
                if (err)
                {
                    fprintf(stderr, "LogFile::File::append() failed %d\n", err);
                    break;
                }
            }
            written += n;
        }
        writtenBytes_ += written;
    }

    void flush()
    {
        ::fflush(fp_);
    }

    off_t writtenBytes() const { return writtenBytes_; }

private:
    size_t write(const char* logline, size_t len)
    {
        return ::fwrite_unlocked(logline, 1, len, fp_);
    }

    FILE* fp_;
    char buffer_[64 * 1024];
    off_t writtenBytes_;
};

LogFile::LogFile(const string& basename, off_t rollSize,
                 bool threadSafe, int flushInterval, int checkEveryN)
    : basename_(basename),
      rollSize_(rollSize),
      flushInterval_(flushInterval),
      checkEveryN_(checkEveryN),
      count_(0),
      mutex_(threadSafe ? new MutexLock : NULL),
      startOfPeriod_(0),
      lastRoll_(0),
      lastFlush_(0)
{
    rollFile();
}

LogFile::~LogFile() = default;

void LogFile::append(const char* logline, int len)
{
    if (mutex_)
    {
        MutexLockGuard lock(*mutex_);
        append_unlocked(logline, len);
    }
    else
    {
        append_unlocked(logline, len);
    }
}

void LogFile::append_unlocked(const char* logline, int len)
{
    file_->append(logline, len);

    if (file_->writtenBytes() > rollSize_)
    {
        rollFile();
    }
    else
    {
        ++count_;
        if (count_ >= checkEveryN_)
        {
            count_ = 0;
            time_t now = ::time(NULL);
            time_t thisPeriod_ = now / kRollPerSeconds_ * kRollPerSeconds_;
            if (thisPeriod_ != startOfPeriod_)
            {
                rollFile();
            }
            else if (now - lastFlush_ > flushInterval_)
            {
                lastFlush_ = now;
                file_->flush();
            }
        }
    }
}

void LogFile::flush()
{
    if (mutex_)
    {
        MutexLockGuard lock(*mutex_);
        file_->flush();
    }
    else
    {
        file_->flush();
    }
}

bool LogFile::rollFile()
{
    time_t now = 0;
    string filename = getLogFileName(basename_, &now);
    time_t start = now / kRollPerSeconds_ * kRollPerSeconds_;

    if (now > lastRoll_)
    {
        lastRoll_ = now;
        lastFlush_ = now;
        startOfPeriod_ = start;
        file_.reset(new File(filename));
        return true;
    }
    return false;
}

string LogFile::getLogFileName(const string& basename, time_t* now)
{
    string filename;
    filename.reserve(basename.size() + 64);
    filename = basename;

    char timebuf[32];
    struct tm tm;
    *now = time(NULL);
    gmtime_r(now, &tm);
    strftime(timebuf, sizeof(timebuf), ".%Y%m%d-%H%M%S.", &tm);
    filename += timebuf;

    filename += ProcessInfo::hostname();

    char pidbuf[32];
    snprintf(pidbuf, sizeof(pidbuf), ".%d", ProcessInfo::pid());
    filename += pidbuf;

    filename += ".log";

    return filename;
}
