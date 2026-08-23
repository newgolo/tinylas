#include "appkit/fileio.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>

#include "appkit/strutil.h"
#include "appkit/tracer.h"

#if defined(_WIN32)
#include <io.h>
#define FOPEN _tfopen
#define FSEEK _fseeki64
#define FTELL _ftelli64
#define FGETPOS _fgetpos64
#define FSETPOS _fsetpos64
#define STAT _stat64
#define LSEEK _lseeki64
#else
#define FOPEN fopen
#define FSEEK fseek
#define FTELL ftell
#define FGETPOS fgetpos
#define FSETPOS fsetpos
#define STAT stat
#define LSEEK lseek
#endif

namespace appkit {

File::File() {}
File::~File() { close(); }

bool File::exists(const std::string& filePath) {
    std::ifstream file(filePath);
    if (file.good()) {
        return true;
    }
    return false;
}

std::string File::readAll(const std::string& fileName) {
    File file;
    if (!file.open(fileName, Mode::ReadOnly)) {
        TRACE_ERR("open file(%s) error: %s", VSTR(fileName), ERRSTR);
        return "";
    }
    return file.readString(-1);
}

sint64 File::getSize(const std::string& fileName) {
    // 打开文件并移动到文件末尾
    std::ifstream file(fileName, std::ios::binary | std::ios::ate);
    if (file.is_open()) {
        std::streamsize fileSize = file.tellg();  // 获取文件指针位置
        file.close();
        return fileSize;
    }
    return 0;
}

bool File::remove(const std::string& fileName) {
    try {
        std::filesystem::path path = fileName;
        std::filesystem::remove(path);
    } catch (const std::filesystem::filesystem_error& e) {
        TRACE_ERR("File::remove, filesystem error: %s!", e.what());
    } catch (const std::exception& e) {
        TRACE_ERR("File::remove, standard error: %s!", e.what());
    }
    return true;
}

bool File::setWMBuffer(uint32 size) {
    if (isOpen()) {
        TRACE_ERR_CLASS("cannot set after file is open!");
        return false;
    }
    if (m_wmBufferSize != 0) {
        TRACE_ERR_CLASS("mm buffer exists!");
        return false;
    }
    if (MOD2N(size, 4096) != 0) {
        TRACE_ERR_CLASS("size should be 4k aligned!");
        return false;
    }
    m_wmBufferSize = size;
    return true;
}

bool File::open(const std::string& fileName, Mode mode) {
    std::string modestr;
    if (fileName.empty()) {
        TRACE_ERR_CLASS("file name is empty!");
        return false;
    }

    switch (mode) {
        case Mode::ReadOnly:
            modestr = "rb";
            break;
        case Mode::ReadWrite:
            modestr = "rb+";
            break;
        case Mode::ReadWriteOrNew:
            modestr = "wb+";  // 打开可读写文件进行写入(存在时会清空文件内容)
            break;
        default:
            TRACE_ERR_CLASS("Unsupport mode(%d)", ENUM_VAL(mode));
            return false;
    }

    if (m_fp) {
        fclose(m_fp);
        m_fp = nullptr;
    }

    if (m_wmBufferSize > 0) {
        m_wmBufferPtr = std::make_unique<char[]>(m_wmBufferSize);
        m_wmBufferPos = 0;
    }

    errno = 0;
    m_fp = fopen(CSTR(fileName), CSTR(modestr));
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) open error: %s.", CSTR(fileName), ERRSTR);
        return false;
    }
    setName(fileName);
    return true;
}

bool File::close() {
    if (m_fp) {
        if (m_wmBufferPtr && m_wmBufferPos > 0) {
            fwrite(m_wmBufferPtr.get(), 1, m_wmBufferPos, m_fp);
            m_wmBufferPtr = nullptr;
            m_wmBufferPos = 0;
        }
        fclose(m_fp);
        m_fp = nullptr;
    }
    return true;
}

bool File::isOpen() { return (!!m_fp); }

int File::readData(char* buf, int len) {
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return RC_ERROR;
    }
    if (!buf || len <= 0) {
        TRACE_ERR_CLASS("parameter error:buf=0x%x,count=%d.", buf, len);
        return RC_ERROR;
    }
    return fread(buf, 1, len, m_fp);
}

int File::writeData(const char* buf, int len) {
    int rc;
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return RC_ERROR;
    }
    if (!buf || len < 0) {
        TRACE_ERR_CLASS("parameter error.");
        return RC_ERROR;
    } else if (len == 0) {
        return 0;
    }
    if (m_wmBufferPtr) {
        char* mmBuffer = m_wmBufferPtr.get();
        auto spaces = m_wmBufferSize - m_wmBufferPos;
        if (len < spaces) {
            memcpy(mmBuffer + m_wmBufferPos, buf, len);
            m_wmBufferPos += len;
        } else {
            uint32 writens = 0;
            uint32 unWritens = len;
            do {
                memcpy(mmBuffer + m_wmBufferPos, buf + writens, spaces);
                rc = fwrite(mmBuffer, 1, m_wmBufferSize, m_fp);
                if (rc != m_wmBufferSize) {
                    TRACE_ERR_CLASS("MM(%d) wirte(%d) error: %s",
                                    m_wmBufferSize, rc, ERRSTR);
                    return rc;
                }
                writens += spaces;
                unWritens -= spaces;
                m_wmBufferPos = 0;
                spaces = m_wmBufferSize;
                if (unWritens < spaces) {
                    memcpy(mmBuffer, buf + writens, unWritens);
                    m_wmBufferPos += unWritens;
                    break;
                }
            } while (unWritens > 0);
        }
        return len;
    }
    rc = fwrite(buf, 1, len, m_fp);
    // fflush(m_fp);
    return rc;
}

bool File::truncate(size_t size) {
    if (!m_fp) {
        return false;
    }
    setPos(size);
    return true;
}

void File::flush() {
    if (m_fp && m_wmBufferPtr && m_wmBufferPos > 0) {
        fwrite(m_wmBufferPtr.get(), 1, m_wmBufferPos, m_fp);
        m_wmBufferPos = 0;
    }
}

bool File::setIOBuffer(uint32 size) {
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return false;
    }
    if (0 != setvbuf(m_fp, nullptr, _IOFBF, size)) {
        TRACE_ERR_CLASS("file(%s) setvbuf error: %s!", name().data(), ERRSTR);
        return false;
    }
    return true;
}

int File::readLine(std::string* lineStr) {
    int rc;
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return RC_ERROR;
    }
    lineStr->clear();
    for (;;) {
        char buf[2] = {0};
        rc = readData(buf, 1);
        if (rc <= 0) {  // 读完或者读取出错
            return ((rc == 0) ? 0 : RC_ERROR);
        } else {
            if (buf[0] == '\n') {
                if (lineStr->back() == '\r') {
                    lineStr->pop_back();
                }
                return lineStr->size();
            }
            lineStr->append(buf);
        }
    }
}

std::string File::readAll() { return File::readAll(name()); }

std::string File::readString(size_t size) {
    std::string result = "";
    char buf[512] = {0};

    if (size <= 0) {
        size = ~(static_cast<size_t>(0));
    }

    size_t blocks = size / sizeof(buf);
    size_t spares = size % sizeof(buf);
    for (auto n = 0; n < blocks; n++) {
        auto len = readData(buf, sizeof(buf));
        if (len <= 0) {
            return result;
        } else {
            result.append(buf, len);
        }
        if (len != sizeof(buf)) {
            return result;
        }
    }
    if (spares > 0) {
        int len = readData(buf, spares);
        if (len > 0) {
            result.append(buf, len);
        }
    }
    return result;
}

sint64 File::getSize() {
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return RC_ERROR;
    }
    auto pos = FTELL(m_fp);  // 保存当前读写位置
    if (FSEEK(m_fp, 0, SEEK_END) < 0) {
        TRACE_ERR_CLASS("fseek end error: %s!", ERRSTR);
        return RC_ERROR;
    }
    auto fileSize = FTELL(m_fp);
    if (fileSize < 0) {
        fileSize = RC_ERROR;
        TRACE_ERR_CLASS("ftell error(%d): %s!", fileSize, ERRSTR);
    }
    FSEEK(m_fp, pos, SEEK_SET);  // 恢复当前读写位置
    return fileSize;
}

bool File::isEnd() {
    auto pos = getPos();
    if (pos < 0 || pos != getSize()) {
        return false;
    }
    return true;
}

sint64 File::getPos() {
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return RC_ERROR;
    }
    if (m_wmBufferSize > 0) {
        flush();
    }
    auto pos = FTELL(m_fp);
    if (pos < 0) {
        TRACE_ERR_CLASS("ftell error(%d): %s!", pos, ERRSTR);
        return RC_ERROR;
    }
    return pos;
}

sint64 File::setPos(sint64 pos) {
    if (!m_fp) {
        TRACE_ERR_CLASS("file(%s) not open!", name().data());
        return RC_ERROR;
    }
    if (m_wmBufferSize > 0) {
        flush();
    }
    auto ret = FSEEK(m_fp, pos, SEEK_SET);
    if (ret < 0) {
        TRACE_ERR_CLASS("fseek(%lld) error(%d): %s!", pos, ret, ERRSTR);
        return RC_ERROR;
    }
    return pos;
}

FilePath::FilePath(const std::string& filePath) : m_filePath(filePath) {}
FilePath::~FilePath() {}
FilePath& FilePath::addPath(const std::string& path) {
    if (m_filePath.back() == '/') {
        m_filePath.append(path);
    } else {
        m_filePath.append("/").append(path);
    }
    return *this;
}

std::string FilePath::dirName() {
    std::string name = "";
    if (m_filePath.empty()) {
        return name;
    }
    std::filesystem::path fp = m_filePath;
    return fp.parent_path().string();
}

std::string FilePath::baseName() {
    std::string name = "";
    if (m_filePath.empty()) {
        return name;
    }
    std::filesystem::path fp = m_filePath;
    return fp.filename().string();
}

std::string FilePath::realPath() {
    try {
        auto path = std::filesystem::canonical(m_filePath);
        return path.string();
    } catch (const std::filesystem::filesystem_error& e) {
        TRACE_ERR_CLASS("filesystem error: %s!", e.what());
    } catch (const std::exception& e) {
        TRACE_ERR_CLASS("standard error: %s!", e.what());
    }
    return "";
}

std::string FilePath::realPath(const std::string& filePath) {
    return FilePath(filePath).realPath();
}

std::string FilePath::suffix() { return StrUtil::suffix(baseName(), "."); }

bool Directory::exists(const std::string& dirPath) {
    try {
        std::filesystem::path p = dirPath;
        if (std::filesystem::exists(p) && std::filesystem::is_directory(p)) {
            return true;
        }
    } catch (const std::filesystem::filesystem_error& e) {
        TRACE_ERR("Directory::exists, filesystem error: %s!", e.what());
    } catch (const std::exception& e) {
        TRACE_ERR("Directory::exists, standard error: %s!", e.what());
    }
    return false;
}

bool Directory::createDir(const std::string& dirPath, bool recursive) {
    if (Directory::exists(dirPath)) {
        return true;
    }
    try {
        std::filesystem::path dir = dirPath;
        if (!std::filesystem::create_directories(dir)) {
            return false;
        }
    } catch (const std::filesystem::filesystem_error& e) {
        TRACE_ERR("Directory::createDir, create dir(%s) error: %s!",
                  dirPath.data(), e.what());
        return false;
    }
    return true;
}

bool Directory::removeDir(const std::string& dirPath, bool recursive) {
    if (dirPath.empty()) {
        return false;
    }
    if (!Directory::exists(dirPath)) {
        return true;
    }
    try {
        std::filesystem::path dir = dirPath;
        if (recursive) {
            auto ret = std::filesystem::remove_all(dir);
            if (ret == static_cast<std::uintmax_t>(-1)) {
                return false;
            }
        } else {
            if (!std::filesystem::remove(dir)) {
                return false;
            }
        }
    } catch (const std::filesystem::filesystem_error& e) {
        TRACE_ERR("Directory::removeDir, remove dir(%s) error: %s!",
                  dirPath.data(), e.what());
        return false;
    }
    return true;
}

std::vector<std::string> Directory::getFileList(const std::string& dirPath,
                                                const std::string& regexp) {
    std::vector<std::string> fileList;
    std::regex regexPattern(regexp);
    try {
        for (const auto& entry : std::filesystem::directory_iterator(dirPath)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().filename().string();
                if (std::regex_match(filename, regexPattern)) {
                    fileList.push_back(filename);
                }
            }
        }
    } catch (const std::filesystem::filesystem_error& e) {
        TRACE_ERR("Directory::getFileList, fs exception: %s", e.what());
    } catch (const std::regex_error& e) {
        TRACE_ERR("Directory::getFileList, regex exception: %s", e.what());
    }
    return fileList;
}
}  // namespace appkit
