#pragma once
#include <map>
#include <string>
#include <type_traits>
#include <vector>

#include "appkit/basetype.h"

/**
 * @brief 参数工具类头文件
 * @file console.h
 */
namespace appkit {
/**
 *  @file   console.h
 *  @class  ArgOption
 *  @brief  参数解析类(自己实现的不依赖于getopt的解析器)
 */
class DECL_EXPORT ArgOption {
    DECL_CLASSMETA(ArgOption)

public:
    ArgOption();
    ~ArgOption();
    bool parseArgs(int argc, char** argv);
    /**
     * @brief 判断参数是否存在
     * @param option 参数名称
     * @return int 参数值个数(-1:option不存在)
     */
    int hasOption(const std::string& option);
    /**
     * @brief 获取参数值
     * @param option 参数名称
     * @return std::vector<std::string> 返回参数值列表
     * @note 当option为空时,返回的是从argv[1]开始的所有参数列表
     */
    std::vector<std::string> getValue(const std::string& option = "");
    /**
     * @brief []运算符重载
     * @param option
     * @return std::vector<std::string>
     */
    std::vector<std::string> operator[](const std::string& option);

private:
    std::map<std::string, std::vector<std::string>> m_optionMap;
    std::vector<std::string> m_argVect;
};

/**
 *  @file   console.h
 *  @class  ConsoleIn
 *  @brief  输入获取类
 */
class DECL_EXPORT ConsoleIn {
    DECL_CLASSMETA(ConsoleIn)

public:
    ConsoleIn();
    virtual ~ConsoleIn();
    /**
     * @brief 等待输入(直至Enter按下才会返回)
     * @return 返回实例引用
     */
    ConsoleIn& waitIn();
    /**
     * @brief 获取输入字符串的长度
     * @return int 字符串长度
     */
    int size();
    /**
     * @brief 获取输入字符串字面值
     * @tparam T 要转换的类型(默认为std::string)
     * @return T 字符串字面值
     */
    template <typename T = std::string>
    T as() {
        T result;
        std::istringstream iss(m_inputStr);
        iss >> result;
        return result;
    }

private:
    std::string m_inputStr{""};
};
}  // namespace appkit
