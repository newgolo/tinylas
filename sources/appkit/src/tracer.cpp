#include "appkit/tracer.h"

#include <stdio.h>
#include <string.h>

#include <iostream>
#include <thread>

#include "appkit/strutil.h"

namespace appkit {
/* 打印长度最大为4096Bytes,超出后显示省略号 */
static const int kTraceMaxLength = 4096;
TraceDuration::TraceDuration(const std::string& tag, uint32 msDuration)
    : m_tag(tag), m_duration(msDuration) {
    m_startTime = Time::fromMono();
}

TraceDuration::~TraceDuration() {
    auto diff = Time::fromMono() - m_startTime;
    if (diff.toMicroSec() / 1000 >= m_duration) {
        TRACE_I("[%s] trace duration: %s s", m_tag.data(),
                diff.toString().data());
    }
}

double TraceDuration::duration() {
    return (Time::fromMono() - m_startTime).toSec();
}

Tracer::Tracer() {
    setvbuf(stdout, nullptr, _IONBF, BUFSIZ);
    m_traceBuffer = std::make_unique<char[]>(kTraceMaxLength);
}

Tracer::~Tracer() {
    if (m_isStart.exchange(false)) {
        try {
            if (m_future.valid()) {
                m_future.get();
            }
        } catch (const std::exception& e) {  // 处理m_future.get()重新抛出的异常
            PRINT("Tracer::~Tracer() error: %s!\n", e.what());
        }
        sinkMsg();  // 打印最后的消息
    }
}

void Tracer::print(int level, const char* format, ...) {
    if (!m_isStart.load() ||
        level < m_level.load()) {  // 打印级别大于等于当前级别的才允许打印
        return;
    }
    LockGuard lock(&m_logMutex);
    char* buf = m_traceBuffer.get();
    memset(buf, 0, kTraceMaxLength);
    va_list argp;
    va_start(argp, format);
    int size = kTraceMaxLength - 1;
    size = vsnprintf(buf, size, format, argp);
    va_end(argp);
    if (size > 0) {
        if (size >= kTraceMaxLength) { /* 超过长度了 */
            buf[kTraceMaxLength - 4] = '.';
            buf[kTraceMaxLength - 3] = '.';
            buf[kTraceMaxLength - 2] = '.';
            buf[kTraceMaxLength - 1] = 0;
            size = kTraceMaxLength;
        }
        std::string out(buf, size);
        m_logVect.emplace_back(out);
    }
}

Tracer& Tracer::setLevel(int level) {
    // tracer本身输出级别只允许设置0~4,但sink输出级别则可以设置为0~N
    if (level >= TRACE_LEVEL_MIN && level <= TRACE_LEVEL_MAX) {
        m_level.store(level);
    }
    // sink输出级别可以被设置为大于TRACE_LEVEL_MAX,这样在sink中可以
    // 按uid来选择性打印EXT消息(只有uid小于等于extLevel的消息才可以打印)
    for (auto& sink : m_sinkVect) {
        sink->onLevelChanged(MAX(TRACE_LEVEL_MIN, level));
    }
    return *this;
}

int Tracer::getLevel() { return m_level.load(); }

Tracer& Tracer::addSink(std::shared_ptr<TracerSink> sink) {
    if (m_isStart.load()) {
        return *this;
    }
    // 只允许加入一个STDSink
    if (sink->__CLASS_NAME() == "STDSink") {
        if (m_hasSTDSink) {
            sink->onLevelChanged(m_level.load());
            return *this;
        } else {
            m_hasSTDSink = true;
        }
    }
    sink->onLevelChanged(m_level.load());
    LockGuard lock(&m_sinkMutex);
    m_sinkVect.emplace_back(std::move(sink));
    return *this;
}

void Tracer::sinkMsg() {
    std::vector<std::string> logVect;
    {
        LockGuard lock(&m_sinkMutex);
        if (m_sinkVect.empty()) {
            return;
        }
    }
    {
        LockGuard lock(&m_logMutex);
        if (m_logVect.empty()) {
            return;
        }
        std::swap(m_logVect, logVect);
    }
    for (auto& log : logVect) {
        int uid = 0;
        switch (log[1]) {
            case 'D':
                uid = TRACE_LEVEL_DBG;
                break;
            case 'I':
                uid = TRACE_LEVEL_INFO;
                break;
            case 'W':
                uid = TRACE_LEVEL_WARN;
                break;
            case 'E':
                uid = TRACE_LEVEL_ERROR;
                break;
            case 'F':
                uid = TRACE_LEVEL_FATAL;
                break;
            case 'C':
                uid = TRACE_LEVEL_INFO;
                log = log.substr(3);
                break;
            case 'L': {
                uid = std::stoi(StrUtil::findString(log, "<", ">").substr(2));
                if (uid <= TRACE_LEVEL_MAX) {
                    continue;
                }
                break;
            }
            default:
                continue;
        }
        LockGuard lock(&m_sinkMutex);
        for (auto& sink : m_sinkVect) {
            sink->sink(uid, log);
        }
    }
}

void Tracer::start() {
    if (!m_isStart.load()) {
        try {
            m_future = std::async(std::launch::async, [&]() -> int {
                m_isStart.store(true);
                Rate rate(10.0f);
                while (m_isStart.load()) {
                    sinkMsg();
                    rate.sleep();
                }
                m_isStart.store(false);
                return ENUM_VAL(RC_OK);
            });
        } catch (const std::exception& e) {  // 当系统资源不够时,抛出系统异常
            PRINT("appkit::Tracer::start() error: %s!\n", e.what());
        }
    }
}

void Tracer::flush() {
    for (auto& sink : m_sinkVect) {
        sink->onFlushed();
    }
}

STDSink::STDSink() {}
STDSink::~STDSink() {}
void STDSink::sink(int uid, const std::string& msg) {
    if (uid < TRACE_LEVEL_MIN || uid > TRACE_LEVEL_MAX) {
        return;
    }
    std::string outMsg;
    switch (uid) {
        case TRACE_LEVEL_DBG:
            outMsg.append("\033[36m\033[1m").append(msg).append("\033[0m");
            break;
        case TRACE_LEVEL_WARN:
            outMsg.append("\033[33m\033[1m").append(msg).append("\033[0m");
            break;
        case TRACE_LEVEL_ERROR:
            outMsg.append("\033[31m\033[1m").append(msg).append("\033[0m");
            break;
        case TRACE_LEVEL_FATAL:
            outMsg.append("\033[43;31m\033[1m").append(msg).append("\033[0m");
            break;
        default:
            outMsg = msg;
            break;
    }
    std::cout << msg << std::endl;
}
}  // namespace appkit
