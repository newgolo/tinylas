#pragma once

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <future>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "appkit/basetype.h"
#include "appkit/datetime.h"
#include "appkit/singleton.h"

/**
 *  @file   tracer.h
 *  @brief  实现调试打印
 *  @note 打印等级高于当前等级的都能打印出来,
 *        如当前级别为1,则DBG(0)等级的信息不会被打印出来,
 *        大于等于当前等级的信息都能打印出来.默认为INFO(1)等级.
 */
#ifndef BUILD_REL_VERSION
#define BUILD_REL_VERSION 0 /**< 打开后只打印REL,WARN和ERR级别的打印 */
#endif

// 打印等级说明:只有大于或等于当前打印等级的消息才能被打印!
#define TRACE_LEVEL_DBG 0   /**< 用于调试信息打印 */
#define TRACE_LEVEL_INFO 1  /**< 用于提示信息打印 */
#define TRACE_LEVEL_WARN 2  /**< 用于警告信息打印 */
#define TRACE_LEVEL_ERROR 3 /**< 用于错误信息打印 */
#define TRACE_LEVEL_FATAL 4 /**< 用于严重错误信息打印(暂未使用) */
#define TRACE_LEVEL_MIN TRACE_LEVEL_DBG
#define TRACE_LEVEL_MAX TRACE_LEVEL_FATAL

/* POSIX标准错误字串 */
#define ERRSTR (strerror(errno))
#define ERRMSG(err) (strerror(err))

// PRINT族打印：无打印等级控制,可通过颜色识别信息等级.
#define PRINT(fmt, ...)             \
    do {                            \
        printf(fmt, ##__VA_ARGS__); \
    } while (0)

#define PRINT_OUT(fmt, ...)              \
    do {                                 \
        printf(fmt "\n", ##__VA_ARGS__); \
    } while (0)

#define PRINT_RED(fmt, ...)                                       \
    do {                                                          \
        printf("\033[31m\033[1m" fmt "\033[0m\n", ##__VA_ARGS__); \
    } while (0)

#define PRINT_GREEN(fmt, ...)                                     \
    do {                                                          \
        printf("\033[32m\033[1m" fmt "\033[0m\n", ##__VA_ARGS__); \
    } while (0)

#define PRINT_YELLOW(fmt, ...)                                    \
    do {                                                          \
        printf("\033[33m\033[1m" fmt "\033[0m\n", ##__VA_ARGS__); \
    } while (0)

#define PRINT_PINK(fmt, ...)                                      \
    do {                                                          \
        printf("\033[35m\033[1m" fmt "\033[0m\n", ##__VA_ARGS__); \
    } while (0)

#define PRINT_CYAN(fmt, ...)                                      \
    do {                                                          \
        printf("\033[36m\033[1m" fmt "\033[0m\n", ##__VA_ARGS__); \
    } while (0)

// 清除当前行并重新打印
#define PRINT_INLINE(fmt, ...)                  \
    do {                                        \
        printf("\033[2K\r" fmt, ##__VA_ARGS__); \
    } while (0)

#define PRINT_DBG(fmt, ...) \
    { PRINT_GREEN("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

#define PRINT_INFO(fmt, ...) \
    { PRINT_CYAN("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

#define PRINT_WARN(fmt, ...) \
    { PRINT_YELLOW("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

#define PRINT_ERR(fmt, ...) \
    { PRINT_RED("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

// TRACE族打印：有打印等级控制,可通过字符标识和颜色识别信息等级.
// TRACE_x        : 打印日志级别
// TRACE_xxx      : 打印日志级别+函数名+行号
// TRACE_xxx_CLASS: 打印日志级别+类名+函数名+行号
#define TRACE_D(fmt, ...)                                                      \
    do {                                                                       \
        appkit::Tracer::getInstance().print(                                   \
            TRACE_LEVEL_DBG, "<D>%s " fmt,                                     \
            appkit::DateTime::getDateTime().toString().data(), ##__VA_ARGS__); \
    } while (0)

#define TRACE_I(fmt, ...)                                                      \
    do {                                                                       \
        appkit::Tracer::getInstance().print(                                   \
            TRACE_LEVEL_INFO, "<I>%s " fmt,                                    \
            appkit::DateTime::getDateTime().toString().data(), ##__VA_ARGS__); \
    } while (0)

#define TRACE_W(fmt, ...)                                                      \
    do {                                                                       \
        appkit::Tracer::getInstance().print(                                   \
            TRACE_LEVEL_WARN, "<W>%s " fmt,                                    \
            appkit::DateTime::getDateTime().toString().data(), ##__VA_ARGS__); \
    } while (0)

#define TRACE_E(fmt, ...)                                                      \
    do {                                                                       \
        appkit::Tracer::getInstance().print(                                   \
            TRACE_LEVEL_ERROR, "<E>%s " fmt,                                   \
            appkit::DateTime::getDateTime().toString().data(), ##__VA_ARGS__); \
    } while (0)

#define TRACE_F(fmt, ...)                                                      \
    do {                                                                       \
        appkit::Tracer::getInstance().print(                                   \
            TRACE_LEVEL_FATAL, "<F>%s " fmt,                                   \
            appkit::DateTime::getDateTime().toString().data(), ##__VA_ARGS__); \
    } while (0)

#define TRACE_L(uid, fmt, ...)                                                 \
    do {                                                                       \
        appkit::Tracer::getInstance().print(                                   \
            uid, "<L%d>%s@" fmt, uid,                                          \
            appkit::DateTime::getDateTime().toString().data(), ##__VA_ARGS__); \
    } while (0)

#define TRACE_DBG(fmt, ...) \
    { TRACE_D("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

#define TRACE_INFO(fmt, ...) \
    { TRACE_I("[%s] " fmt, __FUNCTION__, ##__VA_ARGS__); }

#define TRACE_WARN(fmt, ...) \
    { TRACE_W("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

#define TRACE_ERR(fmt, ...) \
    { TRACE_E("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

#define TRACE_FATAL(fmt, ...) \
    { TRACE_F("[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

// 扩展日志信息打印(uid必须大于TRACE_LEVEL_MAX)
#define TRACE_EXT(uid, fmt, ...) \
    { TRACE_L(uid, "[%s,L%d] " fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__); }

// 带类名的TRACE族打印：仅在C++类中可使用,需要this指针.
#define TRACE_DBG_CLASS(fmt, ...)                                              \
    {                                                                          \
        TRACE_D("[%s::%s,L%d] " fmt, CSTR(this->__CLASS_NAME()), __FUNCTION__, \
                __LINE__, ##__VA_ARGS__);                                      \
    }

#define TRACE_INFO_CLASS(fmt, ...)                                         \
    {                                                                      \
        TRACE_I("[%s::%s] " fmt, CSTR(this->__CLASS_NAME()), __FUNCTION__, \
                ##__VA_ARGS__);                                            \
    }

#define TRACE_WARN_CLASS(fmt, ...)                                             \
    {                                                                          \
        TRACE_W("[%s::%s,L%d] " fmt, CSTR(this->__CLASS_NAME()), __FUNCTION__, \
                __LINE__, ##__VA_ARGS__);                                      \
    }

#define TRACE_ERR_CLASS(fmt, ...)                                              \
    {                                                                          \
        TRACE_E("[%s::%s,L%d] " fmt, CSTR(this->__CLASS_NAME()), __FUNCTION__, \
                __LINE__, ##__VA_ARGS__);                                      \
    }

#define TRACE_FATAL_CLASS(fmt, ...)                                            \
    {                                                                          \
        TRACE_F("[%s::%s,L%d] " fmt, CSTR(this->__CLASS_NAME()), __FUNCTION__, \
                __LINE__, ##__VA_ARGS__);                                      \
    }

// 扩展日志信息打印(uid必须大于TRACE_LEVEL_MAX)
#define TRACE_EXT_CLASS(uid, fmt, ...)                                \
    {                                                                 \
        TRACE_L(uid, "[%s::%s,L%d] " fmt, CSTR(this->__CLASS_NAME()), \
                __FUNCTION__, __LINE__, ##__VA_ARGS__);               \
    }

// 条件断言打印.
#define TRACE_IF(condition)                                                   \
    do {                                                                      \
        if ((condition)) {                                                    \
            TRACE_RED("if(%s)[@%s,L%d]", #condition, __FUNCTION__, __LINE__); \
        }                                                                     \
    } while (0)

#define TRACE_IF_CLASS(condition)                                          \
    do {                                                                   \
        if ((condition)) {                                                 \
            TRACE_RED("if(%s)[@%s::%s,L%d]", #condition,                   \
                      CSTR(this->__CLASS_NAME()), __FUNCTION__, __LINE__); \
        }                                                                  \
    } while (0)

#define TRACE_ASSERT(condition)                                             \
    do {                                                                    \
        if (!(condition)) {                                                 \
            TRACE_ERR("Assert:[%s]!!!", #condition);                        \
            for (;;) {                                                      \
                std::this_thread::sleep_for(std::chrono::milliseconds(10)); \
            }                                                               \
        }                                                                   \
    } while (0)

// 按颜色打印
#define TRACE_RED(fmt, ...)                                       \
    do {                                                          \
        appkit::Tracer::getInstance().print(                      \
            TRACE_LEVEL_INFO, "<C>\033[31m\033[1m" fmt "\033[0m", \
            ##__VA_ARGS__);                                       \
    } while (0)

#define TRACE_GREEN(fmt, ...)                                     \
    do {                                                          \
        appkit::Tracer::getInstance().print(                      \
            TRACE_LEVEL_INFO, "<C>\033[32m\033[1m" fmt "\033[0m", \
            ##__VA_ARGS__);                                       \
    } while (0)

#define TRACE_YELLOW(fmt, ...)                                    \
    do {                                                          \
        appkit::Tracer::getInstance().print(                      \
            TRACE_LEVEL_INFO, "<C>\033[33m\033[1m" fmt "\033[0m", \
            ##__VA_ARGS__);                                       \
    } while (0)

#define TRACE_PINK(fmt, ...)                                      \
    do {                                                          \
        appkit::Tracer::getInstance().print(                      \
            TRACE_LEVEL_INFO, "<C>\033[35m\033[1m" fmt "\033[0m", \
            ##__VA_ARGS__);                                       \
    } while (0)

#define TRACE_CYAN(fmt, ...)                                      \
    do {                                                          \
        appkit::Tracer::getInstance().print(                      \
            TRACE_LEVEL_INFO, "<C>\033[36m\033[1m" fmt "\033[0m", \
            ##__VA_ARGS__);                                       \
    } while (0)

/* 发布版本要去除Debug级别的打印 */
#if BUILD_REL_VERSION
#ifdef PRINT_DBG
#undef PRINT_DBG
#define PRINT_DBG(fmt, ...)
#endif

#ifdef TRACE_D
#undef TRACE_D
#define TRACE_D(fmt, ...)
#endif

#ifdef TRACE_DBG
#undef TRACE_DBG
#define TRACE_DBG(fmt, ...)
#endif

#ifdef TRACE_DBG_CLASS
#undef TRACE_DBG_CLASS
#define TRACE_DBG_CLASS(fmt, ...)
#endif
#endif  // endif(BUILD_REL_VERSION)

namespace appkit {
class TracerSink;
class DECL_EXPORT TraceDuration {
public:
    /**
     * @brief 运行时间记录
     * @param tag
     * @param msDuration 超时时间(超过该时间才打印跟踪记录)
     */
    explicit TraceDuration(const std::string& tag, uint32 msDuration = 0);
    ~TraceDuration();
    double duration();

private:
    std::string m_tag;
    uint32 m_duration;
    Time m_startTime;
};

/**
 *  @class  Tracer
 *  @brief  调试跟踪类
 *  @note   用于程序调试
 */
class DECL_EXPORT Tracer : public Singleton<Tracer> {
    DECL_CLASSMETA(Tracer)
    DECL_SINGLETON(Tracer)

public:
    ~Tracer();
    /**
     *  @brief  调试信息打印
     *  @param  level 打印级别
     *  @param  format 格式化字串
     *  @return void
     */
    void print(int level, const char* format, ...);
    /**
     *  @brief  设置打印级别
     *  @param  level 打印级别
     *  @return void
     *  @note   默认打印级别为TRACE_LEVEL_INFO(不打印DBG信息)
     */
    Tracer& setLevel(int level);
    /**
     *  @brief  获取打印级别
     *  @param  void
     *  @return int 当前打印级别
     */
    int getLevel();
    /**
     * @brief 增加日志输出器
     * @param sink
     * @note 必须在调用start前调用此方法,否则无效!!!
     */
    Tracer& addSink(std::shared_ptr<TracerSink> sink);
    /**
     * @brief 启动日志
     */
    void start();

    /**
     * @brief 刷新日志缓存
     */
    void flush();

private:
    void sinkMsg();

private:
    bool m_hasSTDSink{false};
    std::atomic<int> m_level{TRACE_LEVEL_INFO};
    std::atomic<bool> m_isStart{false};
    std::future<int> m_future;
    std::mutex m_logMutex;
    std::mutex m_sinkMutex;
    std::vector<std::string> m_logVect;
    std::vector<std::shared_ptr<TracerSink>> m_sinkVect;
    std::unique_ptr<char[]> m_traceBuffer{nullptr};
};

class DECL_EXPORT TracerSink {
    DECL_CLASSMETA(TracerSink)
    DECL_PROPERTY_ATOMIC(int, 0, extLevel, setExtLevel)

public:
    TracerSink() = default;
    virtual ~TracerSink() = default;
    virtual void onFlushed() {}
    virtual void onLevelChanged(int level) {}
    /**
     * @brief 日志输出
     * @param uid 日志等级(注意:自定义日志(5~N)需使用TRACE_EXT输出)
     * @param msg 日志信息
     * @note !!!注意:sink方法中不能使用TRACE,否则会死锁!!!
     */
    virtual void sink(int uid, const std::string& msg) = 0;
};

/**
 * @brief 标准输出日志(stdout)
 * @class STDSink
 */
class DECL_EXPORT STDSink : public TracerSink {
    DECL_CLASSMETA(STDSink)
public:
    STDSink();
    virtual ~STDSink();
    void sink(int uid, const std::string& msg) final;
};

// 实现Tracer的流式输出
/************************************************
 *  TraceInfo info;
 *  info << "This is stream output";
 *  TRACE_INFO("%s", info.str().data());
 *************************************************/
class DECL_EXPORT TraceStream : public std::ostringstream {
public:
    explicit TraceStream(int level) : m_level(level) {}
    virtual ~TraceStream() {}
    int level() { return m_level; }

private:
    int m_level{TRACE_LEVEL_INFO};
};

class DECL_EXPORT TraceDebug : public TraceStream {
public:
    TraceDebug() : TraceStream(TRACE_LEVEL_DBG) {}
};

class DECL_EXPORT TraceInfo : public TraceStream {
public:
    TraceInfo() : TraceStream(TRACE_LEVEL_INFO) {}
};

class DECL_EXPORT TraceWarn : public TraceStream {
public:
    TraceWarn() : TraceStream(TRACE_LEVEL_WARN) {}
};

class DECL_EXPORT TraceError : public TraceStream {
public:
    TraceError() : TraceStream(TRACE_LEVEL_ERROR) {}
};
}  // namespace appkit
