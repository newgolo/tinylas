#pragma once
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

#if defined(_WIN32)
#if defined(USE_DLLEXPORT)
#define DECL_EXPORT __declspec(dllexport)
#elif defined(USE_DLLIMPORT)
#define DECL_EXPORT __declspec(dllimport)
#else
#define DECL_EXPORT
#endif
#else
#define DECL_EXPORT
#endif

/** 返回 x 和 y 中较大值. */
#ifndef MAX
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif

/** 返回 x 和 y 中较小值. */
#ifndef MIN
#define MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif

/** 在 min 和 max 区间中取与 x 大小较接近的数值. */
#define CLIP(min, x, max) \
    (((x) > (max)) ? (max) : (((x) < (min)) ? (min) : (x)))

/* 数学计算 */
/** 求正余(避免n为负数时得到负余数)  */
#define MOD(n, m) (((n) % (m) + (m)) % (m))
/** 求2的幂次余: m%N, 条件:N=2^n, N=[0~32],取余转换为位与可以减少运算量 */
#define MOD2N(m, N) (((m) & (N - 1)))
/** 求2N乘法: m*2^n, 将乘法转换为移位运算 */
#define MUL2N(m, n) ((m) << (n))
/** 求2N除法: m/(2^n), 将除法转换为移位运算 */
#define DIV2N(m, n) ((m) >> (n))

#define ROUND_DIV(divided, divider) \
    (((divided) + ((divider) >> 1)) / (divider)) /**< 整除 */
#define ROUND_UP(num, align) \
    (((num) + ((align)-1ULL)) & ~((align)-1ULL))         /**< 向上取整 */
#define ROUND_DOWN(num, align) ((num) & ~((align)-1ULL)) /**< 向下取整 */
/** 取32位无符号数最接近的2^n整数 */
#define ROUND_2N32(num)                 \
    ({                                  \
        uint32_t v32 = (uint32_t)(num); \
        v32--;                          \
        v32 |= v32 >> 1;                \
        v32 |= v32 >> 2;                \
        v32 |= v32 >> 4;                \
        v32 |= v32 >> 8;                \
        v32 |= v32 >> 16;               \
        v32++;                          \
        v32;                            \
    })
#define F_EQUAL(f1, f2) (fabs((f1) - (f2)) < 1e-6) /**< 判断浮点数是否相等 */
#define F_GREATER(f1, f2) (((f1) - (f2)) > 1e-6) /**< 判断f1是否大于f2 */

/* 位计算宏,在C++中建议使用std::bitset */
#define BIT_GET(value, bit) \
    (!!((0x0001 << (bit)) & (value))) /**< 获取value的第bit位的值 */
#define BIT_SET(value, bit) \
    ((0x0001 << (bit)) | (value)) /**< 设置value的第bit位的值 */
#define BIT_CLR(value, bit) \
    ((~(0x0001 << (bit))) & (value)) /**< 清除value的第bit位的值 */

#define INT_BYTE0(n) ((char)(((int)(n)) & 0xFF))          // NOLINT
#define INT_BYTE1(n) ((char)((((int)(n)) >> 8) & 0xFF))   // NOLINT
#define INT_BYTE2(n) ((char)((((int)(n)) >> 16) & 0xFF))  // NOLINT
#define INT_BYTE3(n) ((char)((((int)(n)) >> 24) & 0xFF))  // NOLINT
#define INT_PACK(a, b, c, d) ((sint32)((a) << 24 | (b) << 16 | (c) << 8 | (d)))

#define UNUSED_PARAM(param) \
    { (void)(param); } /**< 消除未使用变量警告 */

/* 强制转换宏 */
#define CAST_CH(val) (static_cast<char>(val))    /**< 强制转换为char */
#define CAST_S8(val) (static_cast<sint8>(val))   /**< 强制转换为sint8 */
#define CAST_U8(val) (static_cast<uint8>(val))   /**< 强制转换为uint8 */
#define CAST_S16(val) (static_cast<sint16>(val)) /**< 强制转换为sint16 */
#define CAST_U16(val) (static_cast<uint16>(val)) /**< 强制转换为uint16 */
#define CAST_S32(val) (static_cast<sint32>(val)) /**< 强制转换为sint32 */
#define CAST_U32(val) (static_cast<uint32>(val)) /**< 强制转换为uint32 */
#define CAST_S64(val) (static_cast<sint64>(val)) /**< 强制转换为sint64 */
#define CAST_U64(val) (static_cast<uint64>(val)) /**< 强制转换为uint64 */
#define CAST_F32(val) (static_cast<float>(val))  /**< 强制转换为float */
#define CAST_F64(val) (static_cast<double>(val)) /**< 强制转换为double */
/** 任意指针强制转换为char* */
#define CAST_CHP(ptr) reinterpret_cast<char*>(reinterpret_cast<void*>(ptr))
/** 任意const指针强制转换为char* */
#define CONST_CAST_CHP(ptr)  \
    reinterpret_cast<char*>( \
        const_cast<void*>(reinterpret_cast<const void*>(ptr)))

/* 字符串操作 */
#define STR(cstr) (std::string(cstr))  /**< char*转换为string */
#define CSTR(stdstr) ((stdstr).data()) /**< string转换为char* */
#define VSTR(stdstr) \
    ((stdstr).empty() ? "(null)" : (stdstr).data()) /**< 可视化字符串 */
#define CH2STR(ch) \
    (std::string(1, static_cast<char>(ch))) /**< 字符转换为string */
/** 结构体对象打包成std::string */
#define STR_PACK(object) std::string(CONST_CAST_CHP(&object), sizeof(object))

#define BUILD_DATE __DATE__ /**< 编译日期(字符串) */
#define BUILD_TIME __TIME__ /**< 编译时间(字符串) */

/** 定义类元方法(给类添加获取类名和类型ID的方法) */
#define DECL_CLASSMETA(ClassName)                          \
private:                                                   \
    std::string __NAME__{#ClassName};                      \
                                                           \
public:                                                    \
    std::string& __CLASS_NAME() { return this->__NAME__; } \
    size_t __CLASS_TYPE() { return typeid(#ClassName).hash_code(); }

/** 定义Ptr指针类型为shared_ptr */
#define DECL_CLASSPTR(T) using Ptr = std::shared_ptr<T>;

/** 定义类属性(生成getter和setter方法) */
#define DECL_PROPERTY(varType, dftVal, getter, setter) \
protected:                                             \
    varType m_##getter{dftVal};                        \
                                                       \
public:                                                \
    varType getter(void) const { return m_##getter; }  \
    void setter(const varType& var) { m_##getter = var; }

/** 定义类属性(仅生成getter方法) */
#define DECL_PROPERTY_RO(varType, dftVal, getter) \
protected:                                        \
    varType m_##getter{dftVal};                   \
                                                  \
public:                                           \
    varType getter(void) const { return m_##getter; }

#define DECL_PROPERTY_ATOMIC(varType, dftVal, getter, setter) \
protected:                                                    \
    std::atomic<varType> m_##getter{dftVal};                  \
                                                              \
public:                                                       \
    varType getter(void) const { return m_##getter.load(); }  \
    void setter(const varType& var) { m_##getter.store(var); }

/** 禁止对象拷贝(删除拷贝构造,移动构造,拷贝赋值,移动赋值) */
#define DECL_UNCOPYABLE(...)                             \
    __VA_ARGS__(const __VA_ARGS__&) = delete;            \
    __VA_ARGS__(__VA_ARGS__&&) = delete;                 \
    __VA_ARGS__& operator=(const __VA_ARGS__&) = delete; \
    __VA_ARGS__& operator=(__VA_ARGS__&&) = delete;

/** 字面量值操作符的宏 */
#define LITERAL_VAL(n, literal) (appkit::operator"" _##literal(n))

/** 枚举相关宏定义 */
#define ENUM_VAL(e) (static_cast<int>(e))
#define ENUM_MAP(e) \
    { ENUM_VAL(e), #e }

namespace appkit {
// long类型在32位系统下长度是4字节,在64位系统下长度是8字节!!!
using sint8 = int8_t;    /**< 8位有符号数 */
using sint16 = int16_t;  /**< 16位有符号数 */
using sint32 = int32_t;  /**< 32位有符号数 */
using sint64 = int64_t;  /**< 64位有符号数 */
using uint8 = uint8_t;   /**< 8位无符号数 */
using uint16 = uint16_t; /**< 16位无符号数 */
using uint32 = uint32_t; /**< 32位无符号数 */
using uint64 = uint64_t; /**< 64位无符号数 */
using fp32 = float;      /**< 32位浮点数 */
using fp64 = double;     /**< 64位浮点数 */

/** 参数占位符(C++11最多可以有29个,我们建议不超过9个) */
const auto PARAM_1 = std::placeholders::_1;
const auto PARAM_2 = std::placeholders::_2;
const auto PARAM_3 = std::placeholders::_3;
const auto PARAM_4 = std::placeholders::_4;
const auto PARAM_5 = std::placeholders::_5;
const auto PARAM_6 = std::placeholders::_6;
const auto PARAM_7 = std::placeholders::_7;
const auto PARAM_8 = std::placeholders::_8;
const auto PARAM_9 = std::placeholders::_9;

/* 字面量操作符(constexpr默认是内联函数) */
constexpr unsigned long long operator"" _KB(unsigned long long n) {
    return n * 1024ULL;
}
constexpr unsigned long long operator"" _MB(unsigned long long n) {
    return n * 1048576ULL;
}
constexpr unsigned long long operator"" _GB(unsigned long long n) {
    return n * 1073741824ULL;
}

/* 数值最大值 */
enum MAX_INT_E {
    MAX_SINT8 = 127,
    MAX_UINT8 = 255,
    MAX_SINT16 = 32767,
    MAX_UINT16 = 65535,
    MAX_SINT32 = 2147483647,
    MAX_UINT32 = 4294967295,
    MAX_SINT64 = 9223372036854775807LL,
    MAX_UINT64 = 18446744073709551615ULL,
};

/* 返回值枚举 */
enum RC_E {
    RC_OK = 0,        /**< 返回值:正常 */
    RC_ERROR = -1,    /**< 返回值:出错 */
    RC_TIMEOUT = -2,  /**< 返回值:超时 */
    RC_IGNORED = -3,  /**< 返回值:忽略 */
    RC_CHKERROR = -4, /**< 返回值:校验失败 */
};

/* 返回状态枚举类 */
enum class DECL_EXPORT Status : sint32 {
    OK = RC_OK,
    Error = RC_ERROR,
    Timeout = RC_TIMEOUT,
    Ignored = RC_IGNORED,
    CheckError = RC_CHKERROR,
};

/* 定义数据类型 */
enum BASETYPE_E {
    BASETYPE_NONE = 0,    /**< 未知类型 */
    BASETYPE_INT,         /**< 整数 */
    BASETYPE_DOUBLE,      /**< 浮点数 */
    BASETYPE_STRING,      /**< 字符串 */
    BASETYPE_INTARRAY,    /**< 整数数组 */
    BASETYPE_DOUBLEARRAY, /**< 浮点数数组 */
    BASETYPE_STRINGARRAY, /**< 字符串数组 */
    BASETYPE_TUPLE,       /**< 元组 */
};

class DECL_EXPORT BuildTime {
    DECL_PROPERTY_RO(uint32, 2000, year)
    DECL_PROPERTY_RO(uint32, 1, month)
    DECL_PROPERTY_RO(uint32, 1, date)
    DECL_PROPERTY_RO(uint32, 0, hour)
    DECL_PROPERTY_RO(uint32, 0, minute)
    DECL_PROPERTY_RO(uint32, 0, second)

public:
    BuildTime() {
        std::string month[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
        char buf[16] = {0};  // "Jan 31 2000"
        sscanf(BUILD_DATE, "%s %u %u", buf, &m_date, &m_year);
        for (auto i = 0; i < 12; ++i) {
            if (memcmp(buf, month[i].data(), 3) == 0) {
                m_month = i + 1;
                break;
            }
        }
        // "12:00:00"
        sscanf(BUILD_TIME, "%u:%u:%u", &m_hour, &m_minute, &m_second);
    }
    std::string toString() {
        char buf[32] = {0};
        snprintf(buf, sizeof(buf), "%d-%02d-%02d %02d:%02d:%02d", m_year,
                 m_month, m_date, m_hour, m_minute, m_second);
        return std::string(buf);
    }
};

class DECL_EXPORT Version3 {
public:
    /**
     * @brief 三段式版本号
     * @param version 必须为"vX.X.X"格式
     */
    Version3() {}
    explicit Version3(const std::string& version);
    explicit Version3(int major, int minor, int patch);
    int majorNum() { return m_major; }
    int minorNum() { return m_minor; }
    int patchNum() { return m_patch; }
    bool operator==(const Version3& ver) const;
    bool operator<(const Version3& ver) const;
    bool operator>(const Version3& ver) const;

private:
    int m_major{0};
    int m_minor{0};
    int m_patch{0};
};

/**
 * @class LockGuard
 * @brief 自动互斥锁
 */
class DECL_EXPORT LockGuard {
public:
    explicit LockGuard(std::mutex* mutex) : m_mutex(mutex) { m_mutex->lock(); }
    virtual ~LockGuard() { m_mutex->unlock(); }
    LockGuard(const LockGuard&) = delete;
    LockGuard(LockGuard&&) = delete;
    LockGuard& operator=(const LockGuard&) = delete;
    LockGuard& operator=(LockGuard&&) = delete;

private:
    std::mutex* m_mutex{nullptr};
};

/**
 * @class ScopeGuard
 * @brief 作用域守护(实现离开作用域后自动清理)
 */
class DECL_EXPORT ScopeGuard {
public:
    explicit ScopeGuard(std::function<void(void)> cleanup)
        : m_cleanup(cleanup) {}
    ~ScopeGuard() {
        if (m_cleanup) {
            m_cleanup();
        }
    }
    ScopeGuard(const ScopeGuard&) = delete;
    ScopeGuard& operator=(const ScopeGuard&) = delete;

private:
    std::function<void(void)> m_cleanup{nullptr};
};

/**
 * @brief 固定长度字符串
 * @tparam T 固定长度(最大长度)
 * @note String类可以使用sizeof,而std::string使用sizeof无法获知占用空间
 *     String<> s1; // 创建一个默认长度为4096的字符串存储空间
 */
template <uint32 T = 4096>
class DECL_EXPORT String {
public:
    String() { memset(m_data, 0, T); }
    explicit String(const char* data, int size) : String() {
        m_size = MIN(T, size);
        memcpy(m_data, data, m_size);
    }
    explicit String(const char* data) : String(data, strlen(data)) {}
    explicit String(const std::string data)
        : String(data.data(), data.size()) {}
    const char* data() { return m_data; }
    bool empty() { return m_size == 0; }
    uint32 size() { return m_size; }
    uint32 capacity() { return T; }
    void clear() {
        m_size = 0;
        memset(m_data, 0, T);
    }
    String& append(const String& str) {
        auto size = MIN((T - m_size), str.m_size);
        memcpy(m_data + m_size, str.m_data, size);
        m_size += size;
        return (*this);
    }
    String& operator=(const String& str) {
        if (this == &str) {
            return (*this);
        }
        m_size = str.m_size;
        memset(m_data, 0, T);
        memcpy(m_data, str.m_data, m_size);
        return (*this);
    }
    bool operator==(const String& str) const {
        if ((m_size == str.m_size) &&
            (memcmp(m_data, str.m_data, m_size) == 0)) {
            return true;
        }
        return false;
    }

private:
    char m_data[T];
    uint32 m_size{0};
};

/**
 * @class Array
 * @brief 数组基类
 * @tparam T
 */
template <typename T>
class DECL_EXPORT Array {
public:
    using V2D = std::vector<std::vector<T>>;
    Array() : m_type(BASETYPE_NONE) {}
    Array(std::initializer_list<T> ilist)
        : m_type(BASETYPE_NONE), m_array(ilist) {}
    virtual ~Array() { m_array.clear(); }
    int type() { return m_type; }
    int size() { return m_array.size(); }
    void clear() { m_array.clear(); }
    T& operator[](int idx) { return m_array[idx]; }
    Array& operator=(const Array& array) {
        if (this == &array) {
            return (*this);
        }
        m_array = array.m_array;
        return (*this);
    }
    Array& append(T item) {
        m_array.push_back(item);
        return *this;
    }
    /**
     * @brief 使用描述字符串初始化
     * @param descString 如:"[1,2,3]","[1.1,2.2,3.3]","[\"aa\",\"bb\"]"
     * @return true 初始化成功
     * @return false 初始化失败
     */
    virtual bool fromString(const std::string& descString) = 0;
    /**
     * @brief 序列化成描述字符串
     * @return std::string 描述字符串
     */
    virtual std::string toString() = 0;
    /**
     * @brief 将数组转换成2D数组
     * @tparam cols 列数
     * @return V2D 二维数组
     */
    template <uint32 cols = 1>
    V2D vect2d() {
        if ((m_array.size() % cols) == 0) {
            auto n = m_array.size() / cols;
            std::vector<std::vector<T>> v2d(n, std::vector<T>(cols));
            for (auto i = 0; i < n; ++i) {
                for (auto j = 0; j < cols; ++j) {
                    v2d[i][j] = m_array[i * cols + j];
                }
            }
            return v2d;
        }
        std::vector<std::vector<T>> empty;
        return empty;
    }

protected:
    int m_type;
    std::vector<T> m_array;
};

/**
 * @class IntArray
 * @brief 整形数组类,例:[1, 2, 3]
 */
class DECL_EXPORT IntArray : public Array<int> {
    DECL_CLASSMETA(IntArray)

public:
    IntArray() { m_type = BASETYPE_INTARRAY; }
    explicit IntArray(const std::vector<int>& array) : IntArray() {
        m_array = array;
    }
    bool fromString(const std::string& descString) final;
    std::string toString() final;
    /**
     * @brief 流输出运算符重载
     * @param os
     * @param array
     * @return std::ostream&
     */
    friend std::ostream& operator<<(std::ostream& os, IntArray& array) {
        os << array.toString();
        return os;
    }
};

/**
 *  @class  DoubleArray
 *  @brief  浮点型数组类,例:[1.01, 2.02, 3.03]
 */
class DECL_EXPORT DoubleArray : public Array<double> {
    DECL_CLASSMETA(DoubleArray)

public:
    DoubleArray() { m_type = BASETYPE_DOUBLEARRAY; }
    explicit DoubleArray(const std::vector<double>& array) : DoubleArray() {
        m_array = array;
    }
    bool fromString(const std::string& descString) final;
    std::string toString() final;
    /**
     * @brief 流输出运算符重载
     * @param os
     * @param array
     * @return std::ostream&
     */
    friend std::ostream& operator<<(std::ostream& os, DoubleArray& array) {
        os << array.toString();
        return os;
    }
};

/**
 * @class StringArray
 * @brief 字符串数组类
 */
class DECL_EXPORT StringArray : public Array<std::string> {
    DECL_CLASSMETA(StringArray)

public:
    StringArray() { m_type = BASETYPE_STRINGARRAY; }
    explicit StringArray(const std::vector<std::string>& array)
        : StringArray() {
        m_array = array;
    }
    bool fromString(const std::string& descString) final;
    std::string toString() final;
    /**
     * @brief 流输出运算符重载
     * @param os
     * @param array
     * @return std::ostream&
     */
    friend std::ostream& operator<<(std::ostream& os, StringArray& array) {
        os << array.toString();
        return os;
    }
};

/**
 * @brief 定长队列(先入先出)
 * @tparam T 队列元素(T需要重载运算符"<")
 */
template <typename T>
class DECL_EXPORT SizeQueue {
private:
    std::deque<T> m_elemQueue;
    std::mutex m_mutex;
    bool m_shift{false};
    uint32 m_maximum;

public:
    /**
     * @brief 定长队列
     * @param size 指定最大长度
     * @param shift 当队列满时是否移出最旧的元素
     */
    explicit SizeQueue(uint32 size, bool shift = false)
        : m_maximum(size), m_shift(shift) {}
    std::deque<T> clone() {
        LockGuard lock(&m_mutex);
        return m_elemQueue;
    }
    bool empty() {
        LockGuard lock(&m_mutex);
        return m_elemQueue.empty();
    }
    bool front(T* elem) {
        LockGuard lock(&m_mutex);
        if (m_elemQueue.empty()) {
            return false;
        }
        *elem = m_elemQueue.front();
        return true;
    }
    bool push(const T& elem) {
        LockGuard lock(&m_mutex);
        if (m_elemQueue.size() >= m_maximum) {
            if (m_shift) {
                m_elemQueue.pop_front();
            } else {
                return false;
            }
        }
        m_elemQueue.emplace_back(elem);
        return true;
    }
    bool pop(T* elem) {
        LockGuard lock(&m_mutex);
        if (!elem || m_elemQueue.size() == 0) {
            return false;
        }
        *elem = m_elemQueue.front();
        m_elemQueue.pop_front();
        return true;
    }
    void clear() {
        LockGuard lock(&m_mutex);
        while (!m_elemQueue.empty()) {
            m_elemQueue.pop_back();
        }
    }
    uint32 size() {
        LockGuard lock(&m_mutex);
        return m_elemQueue.size();
    }
    /**
     * @brief 排序
     * @tparam Compare 比较器
     * @param c
     * @return std::vector<T>
     * @note auto vect = sort([](int a, int b){return a<b;}) // 由小到大排序
     */
    template <typename Compare>
    std::vector<T> sort(Compare c) {
        LockGuard lock(&m_mutex);
        std::sort(m_elemQueue.begin(), m_elemQueue.end(), c);
        std::vector<T> result;
        for (auto elem : m_elemQueue) {
            result.emplace_back(elem);
        }
        return result;
    }
};

/**
 * @brief 优先队列
 * @tparam T 队列元素
 * @tparam Compare
 * 比较器,默认使用less(大顶堆:最大的在top端),T需重载"<"运算符.
 * @note 如果使用greater(小顶堆:最小的在top端),T则需要重载">"运算符.
 */
template <typename T, typename Compare = std::less<T>>
class DECL_EXPORT PrioQueue {
private:
    std::priority_queue<T, std::vector<T>, Compare> m_elemQueue;
    std::mutex m_mutex;
    int m_maxSize{-1};

public:
    explicit PrioQueue(int maxSize = -1) : m_maxSize(maxSize) {}
    bool empty() {
        LockGuard lock(&m_mutex);
        return m_elemQueue.empty();
    }
    bool top(T* elem) {
        LockGuard lock(&m_mutex);
        if (!elem || m_elemQueue.size() == 0) {
            return false;
        }
        *elem = m_elemQueue.top();
        return true;
    }
    bool push(const T& item) {
        LockGuard lock(&m_mutex);
        if (m_maxSize > 0 && m_elemQueue.size() >= m_maxSize) {
            return false;
        }
        m_elemQueue.emplace(item);
        return true;
    }
    bool pop(T* elem) {
        LockGuard lock(&m_mutex);
        if (!elem || m_elemQueue.size() == 0) {
            return false;
        }
        *elem = m_elemQueue.top();
        m_elemQueue.pop();
        return true;
    }
    void clear() {
        LockGuard lock(&m_mutex);
        while (!m_elemQueue.empty()) {
            m_elemQueue.pop();
        }
    }
    uint32 size() {
        LockGuard lock(&m_mutex);
        return m_elemQueue.size();
    }
};

#if 1  // __cplusplus < 201703L
struct nullopt_t {
    explicit constexpr nullopt_t(int) {}
};
constexpr struct nullopt_t nullopt { ENUM_VAL(RC_ERROR) };

template <typename T>
class DECL_EXPORT optional {
public:
    using ValType = std::decay_t<T>;
    // 构造函数
    optional() = default;
    explicit optional(int cond) { m_value.first = cond; }
    explicit optional(nullopt_t) { m_value.first = ENUM_VAL(RC_ERROR); }
    template <typename... Args>
    explicit optional(int cond, Args&&... args)
        : m_value(cond, T(std::forward<Args>(args)...)) {}
    optional(const optional&) = default;
    optional(optional&&) = default;
    // 析构函数
    ~optional() = default;
    // 运算符重载
    optional& operator=(const optional&) = default;
    optional& operator=(optional&&) = default;
    T* operator->() { return &(m_value.second); }
    const T* operator->() const { return &(m_value.second); }
    T& operator*() { return m_value.second; }
    const T& operator*() const { return m_value.second; }
    // 取值函数
    explicit operator bool() const { return m_value.first == ENUM_VAL(RC_OK); }
    T& value() { return m_value.second; }
    const T& value() const { return m_value.second; }
    int error() { return m_value.first; }

private:
    std::pair<int, T> m_value;
};

template <class T>
inline optional<T> make_optional(T&& v) {
    return optional<T>(std::forward<T>(v));
}
template <class T>
inline optional<T> make_optional(T const& v) {
    return optional<T>(v);
}

template <class T>
inline optional<T> make_optional(int cond, T&& v) {
    return optional<T>(cond, std::forward<T>(v));
}

template <class T>
inline optional<T> make_optional(int cond, T const& v) {
    return optional<T>(cond, v);
}
#endif
}  // namespace appkit
