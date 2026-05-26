#ifndef NETLIB_BASE_ATOMIC_H
#define NETLIB_BASE_ATOMIC_H

#include "noncopyable.h"
#include <stdint.h>
#include <atomic>

template<typename T>
class AtomicIntegerT : noncopyable
{
public:
    AtomicIntegerT() : value_(0) {}

    T get() const
    {
        return value_.load(std::memory_order_acquire);
    }

    T getAndAdd(T x)
    {
        return value_.fetch_add(x, std::memory_order_acq_rel);
    }

    T addAndGet(T x)
    {
        return getAndAdd(x) + x;
    }

    T incrementAndGet()
    {
        return addAndGet(1);
    }

    T decrementAndGet()
    {
        return addAndGet(-1);
    }

    void add(T x)
    {
        getAndAdd(x);
    }

    void increment()
    {
        incrementAndGet();
    }

    void decrement()
    {
        decrementAndGet();
    }

    T getAndSet(T newValue)
    {
        return value_.exchange(newValue, std::memory_order_acq_rel);
    }

private:
    std::atomic<T> value_;
};

typedef AtomicIntegerT<int32_t> AtomicInt32;
typedef AtomicIntegerT<int64_t> AtomicInt64;

#endif
