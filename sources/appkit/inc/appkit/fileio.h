#pragma once

#include <memory>
#include <string>

#include "appkit/basetype.h"

namespace appkit {
class DECL_EXPORT File {
    DECL_CLASSMETA(File)
    DECL_PROPERTY(std::string, "", name, setName)

public:
    enum class Mode { ReadOnly, ReadWrite, ReadWriteOrNew };
    using Ptr = std::shared_ptr<File>;

public:
    File();
    virtual ~File();
    static bool exists(const std::string& filePath);
    static std::string readAll(const std::string& fileName);
    static sint64 getSize(const std::string& fileName);
    static bool remove(const std::string& fileName);
    bool setWMBuffer(uint32 size);
    bool open(const std::string& fileName, Mode mode);
    bool close();
    bool isOpen();
    int readData(char* buf, int len);
    int writeData(const char* buf, int len);
	bool truncate(size_t size);
    void flush();
    bool setIOBuffer(uint32 size);
    int readLine(std::string* lineStr);
    std::string readAll();
    std::string readString(size_t size);
    sint64 getSize();
    bool isEnd();
    sint64 getPos();
    sint64 setPos(sint64 pos);

private:
    FILE* m_fp{nullptr};
    uint32 m_wmBufferSize{0};
    uint32 m_wmBufferPos{0};
    std::unique_ptr<char[]> m_wmBufferPtr{nullptr};
};

class DECL_EXPORT FilePath {
    DECL_CLASSMETA(FilePath)

public:
    explicit FilePath(const std::string& filePath);
    ~FilePath();
    FilePath& addPath(const std::string& path);
    const std::string path() { return m_filePath; }
    std::string dirName();
    std::string baseName();
    std::string suffix();
    std::string realPath();
    static std::string realPath(const std::string& filePath);

private:
    std::string m_filePath;
};
class DECL_EXPORT Directory {
    DECL_CLASSMETA(Directory)
public:
    static bool exists(const std::string& dirPath);
    static bool createDir(const std::string& dirPath, bool recursive = false);
    static bool removeDir(const std::string& dirPath, bool recursive = false);
    static std::vector<std::string> getFileList(const std::string& dirPath,
                                                const std::string& regexp);
};
}  // namespace appkit
