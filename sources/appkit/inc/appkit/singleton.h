#pragma once
/**
 * @file singleton.h
 * @brief 单例
 * @code 单例使用例程
 * class Dummy: public Singleton<Dummy>{
 * DECL_SINGLETON(Dummy)
 * public:
 *     virtual ~Dummy();
 *     ...
 * };
 * Dummy::Dummy()
 * {
 * }
 * @endcode
 */

/** 单例模板类子类构造函数定义,用于定义单例模板类子类的构造函数 */
#define DECL_SINGLETON(InstanceClass)              \
private:                                           \
    friend class appkit::Singleton<InstanceClass>; \
    InstanceClass();

namespace appkit {

/**
 * @brief 单例模板类
 * @tparam T
 */
template <typename T>
class Singleton {
public:
    static T& getInstance() {
        static T instance;
        return instance;
    }
    virtual ~Singleton() {}

protected:
    Singleton() {}
    Singleton(const Singleton&) = delete;
    Singleton(Singleton&&) = delete;
    Singleton& operator=(const Singleton&) = delete;
    Singleton& operator=(Singleton&&) = delete;
};

}  // namespace appkit
