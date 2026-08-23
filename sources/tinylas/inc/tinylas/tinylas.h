#pragma once
#include <appkit/basetype.h>
#include <appkit/fileio.h>

#include <memory>
#include <mutex>
#include <string>

namespace tinylas {
using appkit::File;
using appkit::sint16;
using appkit::sint32;
using appkit::sint64;
using appkit::sint8;
using appkit::uint16;
using appkit::uint32;
using appkit::uint64;
using appkit::uint8;

// 点数据记录格式(PDRF),与 LAS 规范的点格式ID一一对应
enum class PointDataFormat {
    XYZI = 0,          // PDRF 0: 20 bytes
    XYZIT,             // PDRF 1: 28 bytes
    XYZIRGB,           // PDRF 2: 26 bytes
    XYZIRGBT,          // PDRF 3: 34 bytes
    XYZIT_WAVE,        // PDRF 4: 57 bytes(波形, 1.3+)
    XYZIRGBT_WAVE,     // PDRF 5: 63 bytes(波形, 1.3+)
    XYZIT16,           // PDRF 6: 30 bytes(1.4+)
    XYZIRGB16,         // PDRF 7: 36 bytes(1.4+)
    XYZIRGBN16,        // PDRF 8: 38 bytes(含NIR, 1.4+)
    XYZIT16_WAVE,      // PDRF 9: 59 bytes(波形, 1.4+)
    XYZIRGBN16_WAVE,   // PDRF 10: 67 bytes(波形, 1.4+)
};

// 各PDRF的点记录长度
static const uint16 kPointDataLength[11] = {20, 28, 26, 34, 57, 63,
                                            30, 36, 38, 59, 67};

// LAS 各版本Public Header Block长度
static const uint16 kLasHeaderSize12 = 227;  // LAS 1.2
static const uint16 kLasHeaderSize13 = 235;  // LAS 1.3
static const uint16 kLasHeaderSize14 = 375;  // LAS 1.4
static const uint16 kLasHeaderSize15 = 393;  // LAS 1.5

// 通用Public Header Block,字段顺序与磁盘布局一致(LAS 1.2~1.5)
// 注意: 1.4/1.5中偏移107/111处的32位字段为Legacy字段,逻辑点数请使用
// numberOfPointRecords / numberOfPointsByReturn(64位)。
#pragma pack(1)
struct LasHeader {
    char signature[4];      // "LASF"
    uint16 sourceID;        // 可不填
    uint16 globalEncoding;  // 0
    uint32 guidData1;       // 可不填
    uint16 guidData2;       // 可不填
    uint16 guidData3;       // 可不填
    uint8 guidData4[8];     // 可不填
    uint8 versionMajor;     // 1
    uint8 versionMinor;     // 2
    char systemIdentifier[32];    // 可不填
    char generatingSoftware[32];  // 可不填
    uint16 creationDay;           // 可不填
    uint16 creationYear;          // 可不填
    uint16 headerSize;            // 头长度(227/235/375/393)
    uint32 pointDataOffset;       // 点云偏移
    uint32 numberOfVLR;           // VLR个数
    uint8 pointDataFormatID;      // 点云格式(PDRF)
    uint16 pointDataRecordLength; // 每个点的数据长度
    // 1.4/1.5 中以下两个32位字段为Legacy字段(点数超过UINT32_MAX时置0)
    uint32 legacyNumberOfPointRecords;     // 回波总点数(32位, 1.2/1.3)
    uint32 legacyNumberOfPointsByReturn[5]; // 各回波点数(32位, 1.2/1.3)
    double xScaleFactor;
    double yScaleFactor;
    double zScaleFactor;
    double xOffset;
    double yOffset;
    double zOffset;
    double xMax;
    double xMin;
    double yMax;
    double yMin;
    double zMax;
    double zMin;
    // LAS 1.3+: 波形数据包记录偏移
    uint64 startOfWaveformDataPacketRecord;
    // LAS 1.4+: 第一个EVLR偏移/EVLR个数
    uint64 startOfFirstEVLR;
    uint32 numberOfEVLRs;
    // 逻辑点数(64位),1.2/1.3 时与32位字段一致
    uint64 numberOfPointRecords;
    uint64 numberOfPointsByReturn[15];
    // LAS 1.5+: GPS时间范围及时间偏移
    double maxGpsTime;
    double minGpsTime;
    uint16 timeOffset;
};
#pragma pack()

struct LasPoint {
    double x;
    double y;
    double z;
    uint16 r;
    uint16 g;
    uint16 b;
    uint16 intensity;
    double gpstime;
    // PDRF 6-10 附加属性
    uint8 classification;        // 分类(0-255)
    uint8 returnNumber;          // 回波序号(1-15)
    uint8 numberOfReturns;       // 回波总数
    uint8 scanDirectionFlag;     // 扫描方向标志
    uint8 edgeOfFlightLine;      // 航线边缘标志
    uint8 scannerChannel;        // 扫描仪通道(0-3)
    uint8 classificationFlags;   // 分类标志(Synthetic/Key-point/Withheld/Overlap)
    uint16 pointSourceID;        // 点源ID
    sint16 scanAngle;            // PDRF 6-10: 扫描角(0.006度/单位)
    sint8 scanAngleRank;         // PDRF 0-5: 扫描角等级(-90~+90度)
    uint8 userData;              // 用户数据
    uint16 nir;                  // PDRF 8/10: 近红外通道
    // 波形(PDRF 4/5/9/10)
    uint8 wavePacketDescriptorIndex;  // 波形描述符索引(0=无波形)
    uint64 byteOffsetToWaveformData;  // 波形数据字节偏移
    uint32 waveformPacketSize;        // 波形包大小
    float returnPointWaveformLocation; // 回波点波形位置(皮秒)
    float dx;  // 波形参数方程X(t)增量
    float dy;  // 波形参数方程Y(t)增量
    float dz;  // 波形参数方程Z(t)增量
};

// LAS 1.2 点记录结构(与磁盘布局一致),保留兼容
struct LasPoint1 {
    sint32 x;
    sint32 y;
    sint32 z;
    uint16 intensity;             // 强度
    uint8 returnNumber : 3;       // 1
    uint8 numberOfReturns : 3;    // 1
    uint8 scanDirectionFlag : 1;  // 可不填
    uint8 edgeOfFlightLine : 1;   // 可不填
    uint8 classification;         // 可不填
    sint8 scanAngleRank;          // 可不填
    uint8 userData;               // 可不填
    uint16 pointSourceID;         // 可不填
    double gpsTime;               // 时间戳
};

// LAS 1.2 format 3 点记录结构(与磁盘布局一致),保留兼容
struct LasPoint3 {
    sint32 x;
    sint32 y;
    sint32 z;
    uint16 intensity;             // 强度
    uint8 returnNumber : 3;       // 1
    uint8 numberOfReturns : 3;    // 1
    uint8 scanDirectionFlag : 1;  // 可不填
    uint8 edgeOfFlightLine : 1;   // 可不填
    uint8 classification;         // 可不填
    sint8 scanAngleRank;          // 可不填
    uint8 userData;               // 可不填
    uint16 pointSourceID;         // 可不填
    double gpsTime;               // 时间戳
    uint16 red;
    uint16 green;
    uint16 blue;
};
#pragma pack()

// 初始化header, 默认LAS 1.2, 可指定版本(1.2~1.5)
void LasHeaderInit(LasHeader* header, const PointDataFormat& format,
                   uint8 versionMajor = 1, uint8 versionMinor = 2);

class LasReader {
    DECL_CLASSMETA(LasReader)
    using Ptr = std::shared_ptr<LasReader>;

public:
    LasReader();
    virtual ~LasReader();

    bool open(const std::string& fileName);
    void close();

    bool readPoint(LasPoint& point);

    const LasHeader& header() const { return m_header; }
    uint64 readPoints() const { return m_readCount; }

private:
    bool decodePoint(const char* buffer, LasPoint& point);

    File m_file;
    LasHeader m_header{0};
    uint64 m_readCount{0};
};

class LasWriter {
    DECL_CLASSMETA(LasWriter)
    using Ptr = std::shared_ptr<LasWriter>;

public:
    LasWriter();
    virtual ~LasWriter();
    bool open(const LasHeader& header, const std::string& fileName,
              uint32 chunkSize = LITERAL_VAL(16, MB));
    bool writePoint(const LasPoint& point);
    sint64 close();
    uint64 recordPoints() { return m_header.numberOfPointRecords; }

private:
    File m_file;
    std::mutex m_mutex;
    LasHeader m_header{0};
    uint64 m_pos{0};
};

}  // namespace tinylas
