#pragma once

#include <time.h>

#include <iostream>
#include <memory>
#include <string>

#include "appkit/basetype.h"

/**
 * @file datetime.h
 * @brief 日期时间
 */
namespace appkit {
/**
 * @class Time
 * @brief 时间类
 */
class DECL_EXPORT Time {
public:
    Time();
    explicit Time(sint64 sec, sint64 us);
    explicit Time(double timestamp);
    explicit Time(sint64 us);
    Time(const Time& time);
    virtual ~Time();
    /**
     * @brief 获取秒数
     * @return sint64
     */
    sint64 sec() const;
    /**
     * @brief 获取微秒数
     * @return sint64
     */
    sint64 usec() const;
    /**
     * @brief 时间转换成字符串
     * @return std::string
     */
    std::string toString() const;
    /**
     * @brief 转换成微秒数
     * @return sint64
     */
    sint64 toMicroSec() const;
    /**
     * @brief 转换为秒
     * @return double
     */
    double toSec() const;
    /**
     * @brief 当前纪元时间(自1970-01-01 00:00:00以来的秒数)
     * @return Time
     * @note 该时间代表当地时间
     */
    static Time fromEpoch();
    /**
     * @brief 当前开机时间(从系统开机的时刻算起)
     * @return Time
     * @note 系统运行时间:"cat /proc/uptime"
     */
    static Time fromMono();
    /**
     * @brief 获取时间间隔
     * @param monoStartTime 起始时间
     * @return sint64
     */
    static sint64 usSinceMono(const Time& monoStartTime);

    static void sleep(const Time& tm);
    /**
     * @brief 是否相近
     * @param time
     * @param usDiffs 允许偏差值(us)
     * @return bool
     * @note 默认偏差值为1000us,正负500us均返回true
     */
    bool isNear(const Time& time, uint32 usDiffs = 1000);

    Time& operator=(const Time& t);
    Time operator+(const Time& t);
    Time operator-(const Time& t);
    bool operator==(const Time& t) const;
    bool operator<(const Time& t) const;
    bool operator>(const Time& t) const;

private:
    sint64 m_sec{0};
    sint64 m_usec{0};
};

/**
 *  @class  DateTime
 *  @brief  日期时间结构体
 */
class DECL_EXPORT DateTime {
    DECL_PROPERTY(uint32, 0, year, setYear)
    DECL_PROPERTY(uint32, 0, month, setMonth)
    DECL_PROPERTY(uint32, 0, day, setDay)
    DECL_PROPERTY(uint32, 0, hour, setHour)
    DECL_PROPERTY(uint32, 0, minute, setMinute)
    DECL_PROPERTY(uint32, 0, second, setSecond)
    DECL_PROPERTY(uint32, 0, msecond, setMSecond)
    DECL_PROPERTY(sint32, -1, dst, setDst)  // 夏令时偏移(小时)

public:
    DateTime();
    explicit DateTime(const Time& epoch);
    DateTime(unsigned int year, unsigned int month, unsigned int day,
             unsigned int hour, unsigned int minute, unsigned int second);
    DateTime(const DateTime& dt);
    ~DateTime();
    Time toEpochTime();
    DateTime toUTC() const;
    uint32 weekday() const;
    /**
     * @brief 转换为字符串格式:"yyyy-mm-dd hh:MM:ss"
     * @return std::string
     */
    std::string toString();
    /**
     * @brief 获取当前日期时间
     * @return DateTime
     */
    static DateTime getDateTime();
    /**
     * @brief 重载赋值符
     * @param dt
     * @return DateTime&
     */
    DateTime& operator=(const DateTime& dt);
    bool operator==(const DateTime& dt) const;
    bool operator<(const DateTime& t) const;
    bool operator>(const DateTime& t) const;
};

class DECL_EXPORT Rate {
    DECL_CLASSPTR(Rate)

public:
    explicit Rate(float frequency = 1);
    ~Rate();
    Rate(const Rate& rate);
    /**
     * @brief 复位
     * @param frequency 频率,大于0时有效,小于0时采用原来的设置
     */
    void reset(float frequency = -1.0f);
    /**
     * @brief 按frequency睡眠
     * @return true
     * @return false
     */
    bool sleep();
    /**
     * @brief 唤醒
     * @param sigma 提前唤醒时间允差(0.0~1.0)
     * @return bool 唤醒成功或失败
     */
    bool wakeup(float sigma = 0.0f);

private:
    Time m_start;
    sint64 m_usInterval;
};

}  // namespace appkit
