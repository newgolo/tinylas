#include "appkit/console.h"
#include "appkit/tracer.h"

namespace appkit {
ArgOption::ArgOption() {}
ArgOption::~ArgOption() {}

bool ArgOption::parseArgs(int argc, char** argv) {
    m_argVect.clear();
    m_optionMap.clear();
    for (auto i = 1; i < argc; i++) {
        m_argVect.emplace_back(std::string(argv[i]));
    }
    std::vector<std::string> valueList;
    std::string option;
    for (auto i = 0; i < m_argVect.size(); i++) {
        std::string arg = m_argVect[i];
        if (arg.size() == 1 && arg.front() == '-') {
            PRINT_ERR("ArgOption, invalid option: %s", CSTR(arg));
            m_argVect.clear();
            m_optionMap.clear();
            return false;
        }
        if (arg.size() >= 2) {
            if (arg.front() == '-') {
                if (!option.empty()) {
                    /* 上一个选项结束 */
                    m_optionMap.insert({option, valueList});
                    option.clear();
                }
                if (arg[1] == '-') {
                    option = arg.substr(2);
                } else {
                    option = arg.substr(1);
                }
                if (option.empty() || !isalpha(option[0]) ||
                    option.find("=") != std::string::npos) {
                    PRINT_ERR("ArgOption invalid option: %s", CSTR(arg));
                    m_argVect.clear();
                    m_optionMap.clear();
                    return false;
                }
                valueList.clear();
                continue;
            }
        }
        if (!option.empty()) {
            valueList.push_back(arg);
        }
    }
    if (!option.empty()) {
        m_optionMap.insert({option, valueList});
    }
    return true;
}

int ArgOption::hasOption(const std::string& option) {
    if (option.empty()) {
        return -1;
    }
    auto iter = m_optionMap.find(option);
    if (iter == m_optionMap.end()) {
        return -1;
    }
    return iter->second.size();
}

std::vector<std::string> ArgOption::getValue(const std::string& option) {
    std::vector<std::string> valueList;
    if (option.empty()) {
        return m_argVect;
    }
    auto iter = m_optionMap.find(option);
    if (iter != m_optionMap.end()) {
        return iter->second;
    }
    return valueList;
}

std::vector<std::string> ArgOption::operator[](const std::string& option) {
    return getValue(option);
}

ConsoleIn::ConsoleIn() {}
ConsoleIn::~ConsoleIn() {}

ConsoleIn& ConsoleIn::waitIn() {
    std::getline(std::cin, m_inputStr);
    return *this;
}

int ConsoleIn::size() { return m_inputStr.size(); }

}  // namespace appkit
