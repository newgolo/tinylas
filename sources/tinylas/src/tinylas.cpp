#include "tinylas/tinylas.h"
#include <appkit/tracer.h>
#include <cmath>
namespace tinylas {
using namespace appkit;  // NOLINT

//===========================================================================
// 小端字节读写辅助(所有目标平台均为小端)
//===========================================================================
static uint16 read16(const char* buf) {
    uint16 v = 0;
    memcpy(&v, buf, 2);
    return v;
}

static sint16 read16s(const char* buf) {
    sint16 v = 0;
    memcpy(&v, buf, 2);
    return v;
}

static uint32 read32(const char* buf) {
    uint32 v = 0;
    memcpy(&v, buf, 4);
    return v;
}

static sint32 read32s(const char* buf) {
    sint32 v = 0;
    memcpy(&v, buf, 4);
    return v;
}

static uint64 read64(const char* buf) {
    uint64 v = 0;
    memcpy(&v, buf, 8);
    return v;
}

static void write16(char* buf, uint16 v) { memcpy(buf, &v, 2); }
static void write16s(char* buf, sint16 v) { memcpy(buf, &v, 2); }
static void write32(char* buf, uint32 v) { memcpy(buf, &v, 4); }
static void write32s(char* buf, sint32 v) { memcpy(buf, &v, 4); }
static void write64(char* buf, uint64 v) { memcpy(buf, &v, 8); }

// 坐标缩放: 四舍五入避免浮点截断误差(1.0/0.001 = 999.999...)
static sint32 scaleCoord(double value, double scale) {
    return CAST_S32(std::llround(value / scale));
}

//===========================================================================
// 版本/格式匹配校验
//===========================================================================
static bool formatAllowedInVersion(uint8 fmt, uint8 versionMinor) {
    if (fmt > 10) {
        return false;
    }
    if (versionMinor <= 2) {
        return fmt <= 3;  // LAS 1.2: PDRF 0-3
    }
    if (versionMinor == 3) {
        return fmt <= 5;  // LAS 1.3: PDRF 0-5
    }
    if (versionMinor == 4) {
        return fmt <= 10;  // LAS 1.4: PDRF 0-10
    }
    return fmt >= 6;  // LAS 1.5: PDRF 6-10
}

//===========================================================================
// Header 序列化/反序列化(按版本)
//===========================================================================
static size_t serializeHeader(const LasHeader& header, char* buf) {
    LasHeader tmp = header;
    // 同步32位Legacy字段(1.4/1.5),1.2/1.3 时该字段即真实值
    tmp.legacyNumberOfPointRecords =
        (header.numberOfPointRecords <= UINT32_MAX)
            ? CAST_U32(header.numberOfPointRecords)
            : 0;
    for (int i = 0; i < 5; i++) {
        tmp.legacyNumberOfPointsByReturn[i] =
            (header.numberOfPointsByReturn[i] <= UINT32_MAX)
                ? CAST_U32(header.numberOfPointsByReturn[i])
                : 0;
    }
    // 结构字段顺序与磁盘布局一致,按版本长度整体拷贝
    size_t size = header.headerSize;
    if (size == 0 || size > sizeof(LasHeader)) {
        size = sizeof(LasHeader);
    }
    memcpy(buf, &tmp, size);
    return size;
}

static void deserializeHeader(LasHeader* header, const char* buf,
                              size_t size) {
    memset(header, 0, sizeof(LasHeader));
    memcpy(header, buf, size);
    if (header->versionMinor < 4) {
        // LAS 1.2/1.3: 逻辑点数来自32位字段
        header->numberOfPointRecords = header->legacyNumberOfPointRecords;
        for (int i = 0; i < 5; i++) {
            header->numberOfPointsByReturn[i] =
                header->legacyNumberOfPointsByReturn[i];
        }
        for (int i = 5; i < 15; i++) {
            header->numberOfPointsByReturn[i] = 0;
        }
    } else {
        // LAS 1.4/1.5: legacy字段非零时采用legacy值,保持与旧版本一致
        if (header->legacyNumberOfPointRecords != 0) {
            header->numberOfPointRecords = header->legacyNumberOfPointRecords;
        }
        for (int i = 0; i < 5; i++) {
            if (header->legacyNumberOfPointsByReturn[i] != 0) {
                header->numberOfPointsByReturn[i] =
                    header->legacyNumberOfPointsByReturn[i];
            }
        }
    }
}

//===========================================================================
// 点记录编解码(PDRF 0-10)
//===========================================================================
static void decodeWaveform(const char* buf, LasPoint& p) {
    p.wavePacketDescriptorIndex = CAST_U8(buf[0]);
    p.byteOffsetToWaveformData = read64(buf + 1);
    p.waveformPacketSize = read32(buf + 9);
    memcpy(&p.returnPointWaveformLocation, buf + 13, 4);
    memcpy(&p.dx, buf + 17, 4);
    memcpy(&p.dy, buf + 21, 4);
    memcpy(&p.dz, buf + 25, 4);
}

static void encodeWaveform(char* buf, const LasPoint& p) {
    buf[0] = CAST_CH(p.wavePacketDescriptorIndex);
    write64(buf + 1, p.byteOffsetToWaveformData);
    write32(buf + 9, p.waveformPacketSize);
    memcpy(buf + 13, &p.returnPointWaveformLocation, 4);
    memcpy(buf + 17, &p.dx, 4);
    memcpy(buf + 21, &p.dy, 4);
    memcpy(buf + 25, &p.dz, 4);
}

bool LasReader::decodePoint(const char* buffer, LasPoint& point) {
    uint8 fmt = m_header.pointDataFormatID;
    if (fmt <= 5) {
        // PDRF 0-5: 20字节核心 + 可选gps/rgb/wave
        point.x = read32s(buffer + 0) * m_header.xScaleFactor;
        point.y = read32s(buffer + 4) * m_header.yScaleFactor;
        point.z = read32s(buffer + 8) * m_header.zScaleFactor;
        point.intensity = read16(buffer + 12);
        uint8 bits = CAST_U8(buffer[14]);
        point.returnNumber = bits & 0x07;
        point.numberOfReturns = (bits >> 3) & 0x07;
        point.scanDirectionFlag = (bits >> 6) & 0x01;
        point.edgeOfFlightLine = (bits >> 7) & 0x01;
        // 分类字节: 低5位为分类值, 高3位为标志位(Synthetic/Key-point/Withheld)
        uint8 clsByte = CAST_U8(buffer[15]);
        point.classification = clsByte & 0x1F;
        point.classificationFlags = (clsByte >> 5) & 0x07;
        point.scanAngleRank = CAST_S8(buffer[16]);
        point.userData = CAST_U8(buffer[17]);
        point.pointSourceID = read16(buffer + 18);
        point.scanAngle = 0;
        point.scannerChannel = 0;
        point.nir = 0;
        point.wavePacketDescriptorIndex = 0;
        point.gpstime = 0;
        point.r = point.g = point.b = 0;
        if (fmt == 1 || fmt == 3 || fmt == 4 || fmt == 5) {
            memcpy(&point.gpstime, buffer + 20, 8);
        }
        if (fmt == 2) {
            point.r = read16(buffer + 20);
            point.g = read16(buffer + 22);
            point.b = read16(buffer + 24);
        } else if (fmt == 3 || fmt == 5) {
            // gps在20-27, RGB在其后
            point.r = read16(buffer + 28);
            point.g = read16(buffer + 30);
            point.b = read16(buffer + 32);
        }
        if (fmt == 4) {
            decodeWaveform(buffer + 28, point);
        } else if (fmt == 5) {
            decodeWaveform(buffer + 34, point);
        }
    } else if (fmt <= 10) {
        // PDRF 6-10: 30字节核心 + 可选rgb/nir/wave
        point.x = read32s(buffer + 0) * m_header.xScaleFactor;
        point.y = read32s(buffer + 4) * m_header.yScaleFactor;
        point.z = read32s(buffer + 8) * m_header.zScaleFactor;
        point.intensity = read16(buffer + 12);
        uint8 b14 = CAST_U8(buffer[14]);
        point.returnNumber = b14 & 0x0F;
        point.numberOfReturns = (b14 >> 4) & 0x0F;
        uint8 b15 = CAST_U8(buffer[15]);
        point.classificationFlags = b15 & 0x0F;
        point.scannerChannel = (b15 >> 4) & 0x03;
        point.scanDirectionFlag = (b15 >> 6) & 0x01;
        point.edgeOfFlightLine = (b15 >> 7) & 0x01;
        point.classification = CAST_U8(buffer[16]);
        point.userData = CAST_U8(buffer[17]);
        point.scanAngle = read16s(buffer + 18);
        point.pointSourceID = read16(buffer + 20);
        memcpy(&point.gpstime, buffer + 22, 8);
        point.scanAngleRank = 0;
        point.r = point.g = point.b = point.nir = 0;
        point.wavePacketDescriptorIndex = 0;
        if (fmt >= 7) {
            point.r = read16(buffer + 30);
            point.g = read16(buffer + 32);
            point.b = read16(buffer + 34);
        }
        if (fmt == 8 || fmt == 10) {
            point.nir = read16(buffer + 36);
        }
        if (fmt == 9) {
            decodeWaveform(buffer + 30, point);
        } else if (fmt == 10) {
            decodeWaveform(buffer + 38, point);
        }
    } else {
        TRACE_ERR_CLASS("unsupported point format: %d!", fmt);
        return false;
    }
    return true;
}

static bool encodePoint(const LasHeader& header, const LasPoint& point,
                        char* buf) {
    uint8 fmt = header.pointDataFormatID;
    // 默认值: 无返回信息时视为第1次回波
    uint8 returnNumber =
        (point.returnNumber == 0) ? 1 : point.returnNumber;
    uint8 numberOfReturns =
        (point.numberOfReturns == 0) ? 1 : point.numberOfReturns;
    memset(buf, 0, header.pointDataRecordLength);
    if (fmt <= 5) {
        write32s(buf + 0, scaleCoord(point.x, header.xScaleFactor));
        write32s(buf + 4, scaleCoord(point.y, header.yScaleFactor));
        write32s(buf + 8, scaleCoord(point.z, header.zScaleFactor));
        write16(buf + 12, point.intensity);
        buf[14] = CAST_CH((returnNumber & 0x07) |
                          ((numberOfReturns & 0x07) << 3) |
                          ((point.scanDirectionFlag & 0x01) << 6) |
                          ((point.edgeOfFlightLine & 0x01) << 7));
        // 分类字节: 低5位为分类值, 高3位为标志位
        buf[15] = CAST_CH((point.classification & 0x1F) |
                          ((point.classificationFlags & 0x07) << 5));
        buf[16] = CAST_CH(point.scanAngleRank);
        buf[17] = CAST_CH(point.userData);
        write16(buf + 18, point.pointSourceID);
        if (fmt == 1 || fmt == 3 || fmt == 4 || fmt == 5) {
            memcpy(buf + 20, &point.gpstime, 8);
        }
        if (fmt == 2) {
            write16(buf + 20, point.r);
            write16(buf + 22, point.g);
            write16(buf + 24, point.b);
        } else if (fmt == 3 || fmt == 5) {
            // gps在20-27, RGB在其后
            write16(buf + 28, point.r);
            write16(buf + 30, point.g);
            write16(buf + 32, point.b);
        }
        if (fmt == 4) {
            encodeWaveform(buf + 28, point);
        } else if (fmt == 5) {
            encodeWaveform(buf + 34, point);
        }
    } else if (fmt <= 10) {
        write32s(buf + 0, scaleCoord(point.x, header.xScaleFactor));
        write32s(buf + 4, scaleCoord(point.y, header.yScaleFactor));
        write32s(buf + 8, scaleCoord(point.z, header.zScaleFactor));
        write16(buf + 12, point.intensity);
        buf[14] = CAST_CH((returnNumber & 0x0F) |
                          ((numberOfReturns & 0x0F) << 4));
        buf[15] = CAST_CH((point.classificationFlags & 0x0F) |
                          ((point.scannerChannel & 0x03) << 4) |
                          ((point.scanDirectionFlag & 0x01) << 6) |
                          ((point.edgeOfFlightLine & 0x01) << 7));
        buf[16] = CAST_CH(point.classification);
        buf[17] = CAST_CH(point.userData);
        write16s(buf + 18, point.scanAngle);
        write16(buf + 20, point.pointSourceID);
        memcpy(buf + 22, &point.gpstime, 8);
        if (fmt >= 7) {
            write16(buf + 30, point.r);
            write16(buf + 32, point.g);
            write16(buf + 34, point.b);
        }
        if (fmt == 8 || fmt == 10) {
            write16(buf + 36, point.nir);
        }
        if (fmt == 9) {
            encodeWaveform(buf + 30, point);
        } else if (fmt == 10) {
            encodeWaveform(buf + 38, point);
        }
    } else {
        TRACE_ERR("unsupported point format: %d!", fmt);
        return false;
    }
    return true;
}

//===========================================================================
// LasHeaderInit
//===========================================================================
void LasHeaderInit(LasHeader* header, const PointDataFormat& format,
                   uint8 versionMajor, uint8 versionMinor) {
    memset(header, 0, sizeof(LasHeader));
    memcpy(header->signature, "LASF", 4);
    header->versionMajor = versionMajor;
    header->versionMinor = versionMinor;
    uint16 headerSize = kLasHeaderSize12;
    if (versionMinor == 3) {
        headerSize = kLasHeaderSize13;
    } else if (versionMinor == 4) {
        headerSize = kLasHeaderSize14;
    } else if (versionMinor >= 5) {
        headerSize = kLasHeaderSize15;
    }
    header->headerSize = headerSize;
    header->pointDataOffset = headerSize;
    uint8 fmt = CAST_U8(format);
    header->pointDataFormatID = fmt;
    header->pointDataRecordLength = kPointDataLength[fmt];
    header->xScaleFactor = 0.001;
    header->yScaleFactor = 0.001;
    header->zScaleFactor = 0.001;
}

//===========================================================================
// LasReader
//===========================================================================
LasReader::LasReader() {}
LasReader::~LasReader() { close(); }

bool LasReader::open(const std::string& fileName) {
    if (m_file.isOpen()) {
        return true;
    }
    if (!m_file.open(fileName, appkit::File::Mode::ReadOnly)) {
        TRACE_ERR_CLASS("open las file failed: %s", fileName.c_str());
        return false;
    }
    // 先读取最小公共头(LAS 1.2 = 227字节)
    char hdrBuf[sizeof(LasHeader)] = {0};
    auto len = m_file.readData(hdrBuf, kLasHeaderSize12);
    if (len != kLasHeaderSize12) {
        TRACE_ERR_CLASS("read las header failed(%d)!", len);
        m_file.close();
        return false;
    }
    if (memcmp(hdrBuf, "LASF", 4) != 0) {
        TRACE_ERR_CLASS("invalid las signature!");
        m_file.close();
        return false;
    }
    uint8 versionMajor = CAST_U8(hdrBuf[24]);
    uint8 versionMinor = CAST_U8(hdrBuf[25]);
    if (versionMajor != 1 || versionMinor < 2 || versionMinor > 5) {
        TRACE_ERR_CLASS("unsupported las version: %d.%d", versionMajor,
                        versionMinor);
        m_file.close();
        return false;
    }
    uint16 headerSize = read16(hdrBuf + 94);
    if (headerSize < kLasHeaderSize12) {
        TRACE_ERR_CLASS("invalid las header size: %d!", headerSize);
        m_file.close();
        return false;
    }
    if (headerSize > sizeof(LasHeader)) {
        // 未来版本扩展头,暂不支持
        TRACE_ERR_CLASS("unsupported las header size: %d!", headerSize);
        m_file.close();
        return false;
    }
    if (headerSize > kLasHeaderSize12) {
        auto len2 =
            m_file.readData(hdrBuf + kLasHeaderSize12,
                            CAST_S32(headerSize - kLasHeaderSize12));
        if (len2 != CAST_S32(headerSize - kLasHeaderSize12)) {
            TRACE_ERR_CLASS("read las header tail failed(%d)!", len2);
            m_file.close();
            return false;
        }
    }
    deserializeHeader(&m_header, hdrBuf, headerSize);
    m_header.headerSize = headerSize;
    if (!formatAllowedInVersion(m_header.pointDataFormatID, versionMinor)) {
        TRACE_ERR_CLASS(
            "point format(%d) not allowed in las version %d.%d!",
            m_header.pointDataFormatID, versionMajor, versionMinor);
        m_file.close();
        return false;
    }
    // 跳到点云数据起始位置
    m_file.setPos(m_header.pointDataOffset);
    m_readCount = 0;
    TRACE_INFO_CLASS(
        "las reader open ok, ver: %d.%d, points: %llu, format: %d, "
        "offset(%.3f, %.3f, %.3f)",
        m_header.versionMajor, m_header.versionMinor,
        CAST_U64(m_header.numberOfPointRecords), m_header.pointDataFormatID,
        m_header.xOffset, m_header.yOffset, m_header.zOffset);
    return true;
}

bool LasReader::readPoint(LasPoint& point) {
    if (m_readCount >= m_header.numberOfPointRecords) {
        return false;
    }
    uint8 fmt = m_header.pointDataFormatID;
    int len = kPointDataLength[fmt];
    // 文件记录长度可能大于标准长度(extra bytes),按文件实际长度读取
    int readLen = m_header.pointDataRecordLength;
    if (readLen < len) {
        TRACE_ERR_CLASS("invalid point record length(%d) for format %d!",
                        readLen, fmt);
        return false;
    }
    char buffer[128] = {0};
    auto ret = m_file.readData(buffer, readLen);
    if (ret != readLen) {
        TRACE_ERR_CLASS("read point[%llu] error(%d)!", CAST_U64(m_readCount),
                        ret);
        return false;
    }
    if (!decodePoint(buffer, point)) {
        return false;
    }
    m_readCount++;
    return true;
}

void LasReader::close() {
    if (m_file.isOpen()) {
        m_file.close();
    }
    m_readCount = 0;
}

//===========================================================================
// LasWriter
//===========================================================================
LasWriter::LasWriter() {}
LasWriter::~LasWriter() {}
bool LasWriter::open(const LasHeader& header, const std::string& fileName,
                     uint32 chunkSize) {
    LockGuard lock(&m_mutex);
    if (m_file.isOpen()) {
        return true;
    }
    if (!formatAllowedInVersion(header.pointDataFormatID,
                                header.versionMinor)) {
        TRACE_ERR_CLASS("point format(%d) not allowed in las version %d.%d!",
                        header.pointDataFormatID, header.versionMajor,
                        header.versionMinor);
        return false;
    }
    memcpy(&m_header, &header, sizeof(LasHeader));
    m_header.xMax = m_header.xOffset;
    m_header.yMax = m_header.yOffset;
    m_header.zMax = m_header.zOffset;
    m_header.xMin = m_header.xOffset;
    m_header.yMin = m_header.yOffset;
    m_header.zMin = m_header.zOffset;
    m_header.maxGpsTime = 0;
    m_header.minGpsTime = 0;
    m_file.setWMBuffer(chunkSize);
    if (!m_file.open(fileName, appkit::File::Mode::ReadWriteOrNew)) {
        return false;
    }
    m_pos = 0;
    char hdrBuf[sizeof(LasHeader)] = {0};
    auto hdrLen = serializeHeader(m_header, hdrBuf);
    auto len = m_file.writeData(hdrBuf, CAST_S32(hdrLen));
    if (len != CAST_S32(hdrLen)) {
        return false;
    }
    m_pos += len;
    TRACE_INFO_CLASS(
        "las writer open ok, ver: %d.%d, format: %d, offset(%.3f, %.3f, "
        "%.3f) write buffer: %u MB.",
        m_header.versionMajor, m_header.versionMinor,
        m_header.pointDataFormatID, m_header.xOffset, m_header.yOffset,
        m_header.zOffset, chunkSize / 1_MB);
    return true;
}

bool LasWriter::writePoint(const LasPoint& point) {
    LockGuard lock(&m_mutex);
    int len = kPointDataLength[m_header.pointDataFormatID];
    char buffer[128] = {0};
    if (!encodePoint(m_header, point, buffer)) {
        return false;
    }
    // 坐标范围(LasPoint.x 为缩放后坐标,实际坐标需加offset)
    if (m_header.numberOfPointRecords == 0) {
        // 首点初始化范围,避免初始值(offset)与实际最小值不一致
        m_header.xMax = m_header.xMin = point.x + m_header.xOffset;
        m_header.yMax = m_header.yMin = point.y + m_header.yOffset;
        m_header.zMax = m_header.zMin = point.z + m_header.zOffset;
    } else {
        m_header.xMax = std::max(point.x + m_header.xOffset, m_header.xMax);
        m_header.yMax = std::max(point.y + m_header.yOffset, m_header.yMax);
        m_header.zMax = std::max(point.z + m_header.zOffset, m_header.zMax);
        m_header.xMin = std::min(point.x + m_header.xOffset, m_header.xMin);
        m_header.yMin = std::min(point.y + m_header.yOffset, m_header.yMin);
        m_header.zMin = std::min(point.z + m_header.zOffset, m_header.zMin);
    }
    // GPS时间范围(LAS 1.5)
    if (point.gpstime != 0) {
        if (m_header.numberOfPointRecords == 0) {
            m_header.maxGpsTime = point.gpstime;
            m_header.minGpsTime = point.gpstime;
        } else {
            m_header.maxGpsTime = std::max(m_header.maxGpsTime, point.gpstime);
            m_header.minGpsTime = std::min(m_header.minGpsTime, point.gpstime);
        }
    }

    auto pos = m_pos;
    auto ret = m_file.writeData(buffer, len);
    if (ret != len) {
        TRACE_ERR_CLASS("write point[%llu] error(%d), format: %d, length: %d!",
                        CAST_U64(m_header.numberOfPointRecords), ret,
                        m_header.pointDataFormatID, len);
        if (ret > 0) {
            m_file.flush();
            m_file.setPos(pos);
        }
        return false;
    }
    m_pos += len;
    m_header.numberOfPointRecords++;
    uint8 returnNumber =
        (point.returnNumber == 0) ? 1 : point.returnNumber;
    if (returnNumber >= 1 && returnNumber <= 15) {
        m_header.numberOfPointsByReturn[returnNumber - 1]++;
    }
    // 每1百万个点更新一次header
    if (MOD2N(m_header.numberOfPointRecords, 1_MB) == 0) {
        m_file.flush();
        m_file.setPos(0);
        char hdrBuf[sizeof(LasHeader)] = {0};
        auto hdrLen = serializeHeader(m_header, hdrBuf);
        len = m_file.writeData(hdrBuf, CAST_S32(hdrLen));
        if (len != CAST_S32(hdrLen)) {
            TRACE_ERR_CLASS("update file header error(%d)!", len);
        }
        m_file.flush();
        m_file.setPos(m_pos);
    }
    return true;
}

sint64 LasWriter::close() {
    LockGuard lock(&m_mutex);
    m_file.flush();
    m_file.setPos(0);
    char hdrBuf[sizeof(LasHeader)] = {0};
    auto hdrLen = serializeHeader(m_header, hdrBuf);
    auto len = m_file.writeData(hdrBuf, CAST_S32(hdrLen));
    if (len != CAST_S32(hdrLen)) {
        TRACE_ERR_CLASS("update file header error(%d)!", len);
    }
    m_file.flush();
    auto totalBytes = m_file.getSize();
    m_file.close();
    return totalBytes;
}

}  // namespace tinylas
