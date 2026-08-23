#include "appkit/datetime.h"

#include <stdio.h>
#include <chrono>
#include <climits>
#include <cmath>
#include <ctime>
#include <thread>

#include "appkit/fileio.h"
#include "appkit/strutil.h"
#include "appkit/tracer.h"

namespace appkit {
Time::Time() : m_sec(0), m_usec(0) {}
Time::Time(sint64 sec, sint64 us) {
    m_sec = sec + us / 1000000;
    m_usec = us % 1000000;
}

Time::Time(double timestamp) {
    auto usec = (timestamp - static_cast<sint64>(timestamp)) * 1e6;
    m_sec = static_cast<sint64>(timestamp);
    m_usec = static_cast<sint64>(usec);
}

Time::Time(sint64 us) {
    m_sec = us / 1000000;
    m_usec = us % 1000000;
}

Time::Time(const Time& time) {
    m_sec = time.m_sec;
    m_usec = time.m_usec;
}

Time::~Time() {}

sint64 Time::sec() const { return m_sec; }

sint64 Time::usec() const { return m_usec; }

std::string Time::toString() const {
    return StrUtil::format("%ld.%06d", m_sec, m_usec);
}

sint64 Time::toMicroSec() const {
    sint64 microSeconds = m_sec * 1000000ULL + m_usec;
    return microSeconds;
}

double Time::toSec() const {
    return static_cast<double>(m_sec) + m_usec * 0.000001f;
}

Time Time::fromEpoch() {
    auto now = std::chrono::system_clock::now();
    auto ustamp = std::chrono::duration_cast<std::chrono::microseconds>(
                      now.time_since_epoch())
                      .count();
    Time currTime(ustamp);
    return currTime;
}

Time Time::fromMono() {
    auto now = std::chrono::steady_clock::now();
    auto ustamp = std::chrono::duration_cast<std::chrono::microseconds>(
                      now.time_since_epoch())
                      .count();
    Time currTime(ustamp);
    return currTime;
}

sint64 Time::usSinceMono(const Time& monoStartTime) {
    Time diffTime = Time::fromMono() - monoStartTime;
    return diffTime.toMicroSec();
}

void Time::sleep(const Time& tm) {
    std::this_thread::sleep_for(std::chrono::microseconds(tm.toMicroSec()));
}

bool Time::isNear(const Time& time, uint32 usDiffs) {
    auto diff = std::llabs(toMicroSec() - time.toMicroSec());
    return (diff > (usDiffs >> 1)) ? false : true;
}

Time& Time::operator=(const Time& t) {
    m_sec = t.m_sec;
    m_usec = t.m_usec;
    return *this;
}

Time Time::operator+(const Time& time) {
    Time result;
    result.m_sec = m_sec + time.m_sec;
    result.m_usec = m_usec + time.m_usec;
    while (result.m_usec >= 1000000) {
        result.m_sec++;
        result.m_usec -= 1000000;
    }
    return result;
}

Time Time::operator-(const Time& time) {
    Time result;
    result.m_usec = m_usec - time.m_usec;
    if (result.m_usec < 0) {
        result.m_usec += 1000000;
        result.m_sec = m_sec - time.m_sec - 1;
    } else {
        result.m_sec = m_sec - time.m_sec;
    }
    return result;
}

bool Time::operator==(const Time& t) const {
    return ((t.m_sec == this->m_sec) && (t.m_usec == this->m_usec));
}

bool Time::operator<(const Time& t) const {
    if (this->m_sec > t.m_sec) {
        return false;
    } else if (this->m_sec < t.m_sec) {
        return true;
    } else if (this->m_usec >= t.m_usec) {
        return false;
    }
    return true;
}

bool Time::operator>(const Time& t) const {
    if (this->m_sec < t.m_sec) {
        return false;
    } else if (this->m_sec > t.m_sec) {
        return true;
    } else if (this->m_usec <= t.m_usec) {
        return false;
    }
    return true;
}

DateTime::DateTime() {}

DateTime::DateTime(const Time& epoch) {
    std::time_t t = epoch.sec();
    // UTC时间转本地时间
    std::tm tmTime = *std::localtime(&t);
    setSecond(tmTime.tm_sec);
    setMinute(tmTime.tm_min);
    setHour(tmTime.tm_hour);
    setDay(tmTime.tm_mday);
    setMonth(tmTime.tm_mon + 1);
    setYear(tmTime.tm_year + 1900);
}

DateTime::DateTime(uint32 year, uint32 month, uint32 day, uint32 hour,
                   uint32 minute, uint32 second) {
    setYear(year);
    setMonth(month);
    setDay(day);
    setHour(hour);
    setMinute(minute);
    setSecond(second);
}

DateTime::DateTime(const DateTime& dt) {
    m_year = dt.m_year;
    m_month = dt.m_month;
    m_day = dt.m_day;
    m_hour = dt.m_hour;
    m_minute = dt.m_minute;
    m_second = dt.m_second;
}
DateTime::~DateTime() {}

Time DateTime::toEpochTime() {
    std::tm currTm;
    currTm.tm_year = m_year - 1900;
    currTm.tm_mon = m_month - 1;
    currTm.tm_mday = m_day;
    currTm.tm_hour = m_hour;
    currTm.tm_min = m_minute;
    currTm.tm_sec = m_second;
    currTm.tm_isdst = -1;  // 实施夏令时为1,不实施时为0,未知为-1
    // 本地时间转纪元时间(从1970/01/01 00:00:00开始的时间)
    std::time_t seconds = std::mktime(&currTm);
    if (seconds < 0) {
        seconds = 0;
    }
    return Time(seconds, 0);
}

DateTime DateTime::toUTC() const {
    // 当前时间转UTC时间戳
    DateTime dt(*this);
    auto utcTime = dt.toEpochTime();
    // UTC时间戳转换成年月日时分秒
    std::time_t seconds = utcTime.sec();
    std::tm tmTime = *std::gmtime(&seconds);  // 转换时不考虑时区
    dt.setMSecond(utcTime.usec() / 1000);
    dt.setSecond(tmTime.tm_sec);
    dt.setMinute(tmTime.tm_min);
    dt.setHour(tmTime.tm_hour);
    dt.setDay(tmTime.tm_mday);
    dt.setMonth(tmTime.tm_mon + 1);
    dt.setYear(tmTime.tm_year + 1900);
    return dt;
}

/* 蔡勒(Zeller)公式:
 * 1582年10月4日或之前: w=y+[y/4]+[c/4]-2c+[13(m+1)/5]+d+2
 * 1582年10月4日之后: w=y+[y/4]+[c/4]-2c+[13(m+1)/5]+d-1
 * y为年份后两位,c为年份前两位,m取值为3~14(1/2月份看作是前一年的13/14月份),d为日期
 * 2020-02-14: 19+4+5-40+39+14-1=40  40%7=5
 * 如果结果是负数,需转换为正数: Week = (w%7+7)%7
 */
uint32 DateTime::weekday() const {
    int tmp, y, c, m, d;
    if (m_month <= 2) {
        tmp = m_year - 1;
        m = 12 + m_month;
    } else {
        tmp = m_year;
        m = m_month;
    }
    y = tmp % 100;
    c = tmp / 100;
    d = m_day;
    tmp = m_year * 10000 + m_month * 100 + m_day;
    if (tmp <= 15821004) {
        tmp = y + y / 4 + c / 4 - (c << 1) + (13 * (m + 1) / 5) + d + 2;
    } else {
        tmp = y + y / 4 + c / 4 - (c << 1) + (13 * (m + 1) / 5) + d - 1;
    }
    return (tmp < 0) ? (((tmp % 7) + 7) % 7) : (tmp % 7);
}

std::string DateTime::toString() {
    return StrUtil::format("%d-%02d-%02d %02d:%02d:%02d.%03d", m_year, m_month,
                           m_day, m_hour, m_minute, m_second, m_msecond);
}

DateTime DateTime::getDateTime() {
    std::time_t nowTime = std::time(nullptr);
    std::tm tmTime = *std::localtime(&nowTime);  // 当前时间戳转换为本地时间
    // 转换成年月日时分秒表示
    DateTime dateTime;
    dateTime.setMSecond(Time::fromEpoch().usec() / 1000);
    dateTime.setSecond(tmTime.tm_sec);
    dateTime.setMinute(tmTime.tm_min);
    dateTime.setHour(tmTime.tm_hour);
    dateTime.setDay(tmTime.tm_mday);
    dateTime.setMonth(tmTime.tm_mon + 1);
    dateTime.setYear(tmTime.tm_year + 1900);
    dateTime.setDst(tmTime.tm_isdst);
    return dateTime;
}

DateTime& DateTime::operator=(const DateTime& dt) {
    m_year = dt.m_year;
    m_month = dt.m_month;
    m_day = dt.m_day;
    m_hour = dt.m_hour;
    m_minute = dt.m_minute;
    m_second = dt.m_second;
    return *this;
}

bool DateTime::operator==(const DateTime& dt) const {
    return ((dt.m_year == this->m_year) && (dt.m_month == this->m_month) &&
            (dt.m_day == this->m_day) && (dt.m_hour == this->m_hour) &&
            (dt.m_minute == this->m_minute) && (dt.m_second == this->m_second));
}

bool DateTime::operator<(const DateTime& dt) const {
    auto t1 = DateTime(*this).toEpochTime();
    auto t2 = DateTime(dt).toEpochTime();
    return (t1 < t2);
}

bool DateTime::operator>(const DateTime& dt) const {
    auto t1 = DateTime(*this).toEpochTime();
    auto t2 = DateTime(dt).toEpochTime();
    return (t1 > t2);
}

Rate::Rate(float frequency) {
    m_start = Time::fromMono();
    m_usInterval = CAST_S64(1000000.0f / fabs(frequency));
    m_usInterval = CLIP(1, m_usInterval, MAX_SINT64);
}

Rate::Rate(const Rate& rate) {
    m_start = Time::fromMono();
    m_usInterval = rate.m_usInterval;
}

Rate::~Rate() {}

void Rate::reset(float frequency) {
    if (frequency > 0.0f) {
        m_usInterval = CAST_S64(1000000.0f / frequency);
        m_usInterval = CLIP(1, m_usInterval, MAX_SINT64);
    }
    m_start = Time::fromMono();
}

bool Rate::sleep() {
    auto us = Time::usSinceMono(m_start);
    if (us < m_usInterval) {
        Time::sleep(Time(m_usInterval - us));
    }
    us = Time::usSinceMono(m_start);
    if (us >= (m_usInterval << 1)) {
        m_start = Time::fromMono();
    } else {
        m_start = m_start + Time(m_usInterval);
    }
    return true;
}

bool Rate::wakeup(float sigma) {
    auto us = Time::usSinceMono(m_start);
    if (us >= m_usInterval) {
        if (us - m_usInterval >= m_usInterval) {
            m_start = Time::fromMono();
        } else {
            m_start = m_start + Time(m_usInterval);
        }
        return true;
    } else if (!F_EQUAL(0.0f, sigma)) {
        auto diff = m_usInterval - us;
        auto toler = static_cast<uint32>(m_usInterval * sigma);
        if (diff <= toler) {
            m_start = m_start + Time(m_usInterval);
            return true;
        }
    }
    return false;
}
}  // namespace appkit
