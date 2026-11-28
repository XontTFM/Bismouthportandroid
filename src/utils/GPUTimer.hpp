#pragma once

#include <common.hpp>
#include <profiler.hpp>

class GPUTimer {
public:
    inline GPUTimer(const char* name)
        : name(name), time(0), queryObject(0)
    {
#ifdef GEODE_IS_WINDOWS
        glGenQueries(1, &queryObject);
#endif
        profiler::addTimer(this);
    }

    inline ~GPUTimer() {
#ifdef GEODE_IS_WINDOWS
        glDeleteQueries(1, &queryObject);
#endif
        profiler::removeTimer(this);
    }

    inline void start() {
#ifdef GEODE_IS_WINDOWS
        if (profiler::isTakingGPUTime)
            glBeginQuery(GL_TIME_ELAPSED, queryObject);
#endif
    }

    inline void stop() {
#ifdef GEODE_IS_WINDOWS
        if (profiler::isTakingGPUTime) {
            glEndQuery(GL_TIME_ELAPSED);
            glGetQueryObjecti64v(queryObject, GL_QUERY_RESULT, &time);
        }
#endif
    }

    inline const char* getName() const { return name; }
    inline i64 getTime() const { return time; }

private:
    i64 time;
    const char* name;
    u32 queryObject;
};