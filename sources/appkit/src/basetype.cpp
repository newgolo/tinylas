
#include <stdio.h>
#include <stdlib.h>

#include "appkit/basetype.h"
#include "appkit/strutil.h"

namespace appkit {
Version3::Version3(const std::string& version) {
    if (!version.empty()) {
        auto ver = StrUtil::toLower(version);
        if (ver.front() == 'v' || ver.front() == 'V') {
            ver = ver.substr(1);
            auto sections = StrUtil::splitString(ver, ".", false);
            if (sections.size() >= 3) {
                if (StrUtil::isIntString(sections[0]) &&
                    StrUtil::isIntString(sections[1])) {
                    m_major = std::stoi(sections[0]);
                    m_minor = std::stoi(sections[1]);
                    m_patch = StrUtil::stoi(sections[2]);
                }
            }
        }
    }
}

Version3::Version3(int major, int minor, int patch) {
    if (major < 0 || minor < 0 || patch < 0) {
        return;
    }
    m_major = major;
    m_minor = minor;
    m_patch = patch;
}

bool Version3::operator==(const Version3& ver) const {
    return ((ver.m_major == this->m_major) && (ver.m_minor == this->m_minor) &&
            (ver.m_patch == this->m_patch));
}

bool Version3::operator<(const Version3& ver) const {
    if (this->m_major < ver.m_major) {
        return true;
    } else if (this->m_major > ver.m_major) {
        return false;
    } else {
        if (this->m_minor < ver.m_minor) {
            return true;
        } else if (this->m_minor > ver.m_minor) {
            return false;
        } else {
            return (this->m_patch < ver.m_patch);
        }
    }
}

bool Version3::operator>(const Version3& ver) const {
    if (this->m_major > ver.m_major) {
        return true;
    } else if (this->m_major < ver.m_major) {
        return false;
    } else {
        if (this->m_minor > ver.m_minor) {
            return true;
        } else if (this->m_minor < ver.m_minor) {
            return false;
        } else {
            return (this->m_patch > ver.m_patch);
        }
    }
}

bool IntArray::fromString(const std::string& descString) {
    m_array.clear();
    std::vector<std::string> strArray =
        StrUtil::cutString(descString, "[", "]", ",");
    int arraySize = strArray.size();
    if (arraySize > 0) {
        for (auto i = 0; i < arraySize; i++) {
            m_array.push_back(std::stoi(strArray[i]));
        }
        return true;
    }
    return false;
}

std::string IntArray::toString() {
    int arraySize = m_array.size();
    std::string descString = "[";
    for (auto i = 0; i < arraySize; i++) {
        char buf[32] = {0};
        snprintf(buf, sizeof(buf), "%d", m_array[i]);
        descString += buf;
        if (i < (arraySize - 1)) {
            descString += ",";
        }
    }
    descString += "]";
    return descString;
}

bool DoubleArray::fromString(const std::string& descString) {
    m_array.clear();
    std::vector<std::string> strArray =
        StrUtil::cutString(descString, "[", "]", ",");
    int arraySize = strArray.size();
    if (arraySize > 0) {
        for (auto i = 0; i < arraySize; i++) {
            m_array.push_back(std::stof(strArray[i]));
        }
        return true;
    }
    return false;
}

std::string DoubleArray::toString() {
    int arraySize = m_array.size();
    std::string descString = "[";
    for (auto i = 0; i < arraySize; i++) {
        char buf[32] = {0};
        snprintf(buf, sizeof(buf), "%lf", m_array[i]);
        descString += buf;
        if (i < (arraySize - 1)) {
            descString += ",";
        }
    }
    descString += "]";
    return descString;
}

bool StringArray::fromString(const std::string& descString) {
    m_array.clear();
    std::string tmpString = StrUtil::trimTailBlank(descString);
    int strLen = tmpString.size();
    if (strLen < 2 || tmpString[0] != '[' || tmpString[strLen - 1] != ']') {
        return false;
    }
    int quotNum = 0;
    int commaNum = 0;
    std::string item;
    for (auto i = 1; i < strLen - 1; i++) {
        if (tmpString[i] == '\"') {
            quotNum++;
            if (quotNum % 2 == 1) {
                item = "";
                commaNum = 0;
            } else {
                m_array.emplace_back(item);
            }
            continue;
        } else {
            if (quotNum % 2 == 0) {
                if (tmpString[i] == ' ') {
                    continue;
                } else if (tmpString[i] == ',') {
                    commaNum++;
                    if (commaNum > 1) {
                        item = "";
                        m_array.emplace_back(item);
                    }
                } else {
                    m_array.clear();
                    return false;
                }
            } else {
                item.append(1, tmpString[i]);
            }
        }
    }
    if (quotNum % 2 == 1) {
        m_array.clear();
        return false;
    }
    return true;
}

std::string StringArray::toString() {
    int arraySize = m_array.size();
    std::string descString = "[";
    for (auto i = 0; i < arraySize; i++) {
        descString += "\"";
        descString += m_array[i];
        descString += "\"";
        if (i < (arraySize - 1)) {
            descString += ",";
        }
    }
    descString += "]";
    return descString;
}
}  // namespace appkit
