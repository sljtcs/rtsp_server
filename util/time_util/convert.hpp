#pragma once
#include <chrono>

#ifdef __linux__
    #include <sys/time.h>
#else
    #include <winsock2.h>
#endif

namespace time_util
{
    inline timeval
    chronoToTimeval(const std::chrono::time_point<std::chrono::steady_clock>& in)
    {
        struct timeval out;
        auto us = std::chrono::duration_cast<std::chrono::microseconds>(in.time_since_epoch());
        out.tv_sec  = static_cast<long>(us.count() / 1'000'000);
        out.tv_usec = static_cast<long>(us.count() % 1'000'000);
        return out;
    }

    inline std::chrono::time_point<std::chrono::steady_clock>
    timevalToChrono(const timeval& in)
    {
        auto us = std::chrono::seconds(in.tv_sec) + std::chrono::microseconds(in.tv_usec);
        return std::chrono::time_point<std::chrono::steady_clock>(duration_cast<std::chrono::steady_clock::duration>(us));
    }
}

namespace time_util
{
    inline timeval
    SecondToTimeval(double in)
    {
        timeval out;
        out.tv_sec = static_cast<long>(in);
        out.tv_usec = static_cast<long>((in - out.tv_sec) * 1'000'000.0);
        return out;
    }
    inline double
    timevalToSecond(const timeval& in)
    {
        return static_cast<double>(in.tv_sec) + static_cast<double>(in.tv_usec) / 1'000'000.0;
    }

    inline std::chrono::time_point<std::chrono::steady_clock>
    SecondToChrono(double in)
    {
        return std::chrono::steady_clock::time_point(std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(in)));
    }
    inline double
    ChronoToSecond(const std::chrono::time_point<std::chrono::steady_clock>& in)
    {
        return duration_cast<std::chrono::duration<double>>(in.time_since_epoch()).count();
    }
}