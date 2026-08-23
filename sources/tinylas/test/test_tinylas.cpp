/******************************************************************************
 * tinylas 单元测试
 * 使用 appkit cppunit 框架
 ******************************************************************************/
#include <appkit/cppunit.h>
#include <tinylas/tinylas.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

using namespace appkit::test;  // NOLINT
using namespace tinylas;       // NOLINT

namespace {
// 测试用临时文件路径
std::string testPath(const char* name) {
    return std::string("/tmp/tinylas_ut_") + name + ".las";
}

// 填充一个点(全部字段)
void fillPoint(LasPoint& p, double x) {
    p.x = x;
    p.y = x + 1.0;
    p.z = x + 2.0;
    p.r = (uint16)(x * 10);
    p.g = (uint16)(x * 20);
    p.b = (uint16)(x * 30);
    p.intensity = (uint16)(x * 100);
    p.gpstime = 100000.5 + x;
    p.classification = (uint8)(x + 1);
    p.returnNumber = 1;
    p.numberOfReturns = 1;
    p.scanDirectionFlag = 1;
    p.edgeOfFlightLine = 0;
    p.scannerChannel = 2;
    p.classificationFlags = 0x05;
    p.pointSourceID = 7;
    p.scanAngle = (sint16)(x * 100);
    p.scanAngleRank = (sint8)x;
    p.userData = 9;
    p.nir = (uint16)(x * 40);
    p.wavePacketDescriptorIndex = 3;
    p.byteOffsetToWaveformData = 1024 + (uint64)(x * 1000);
    p.waveformPacketSize = 256;
    p.returnPointWaveformLocation = 12.5f;
    p.dx = 0.1f;
    p.dy = 0.2f;
    p.dz = 0.3f;
}

// 按PDRF检查点字段(参数名与cppunit宏约定一致)
void checkPoint(TestResult& result_, const SimpleString& name_,
                const LasPoint& p, double x, uint8 fmt) {
    DOUBLES_EQUAL(x, p.x, 1e-9);
    DOUBLES_EQUAL(x + 1.0, p.y, 1e-9);
    DOUBLES_EQUAL(x + 2.0, p.z, 1e-9);
    LONGS_EQUAL((uint16)(x * 100), p.intensity);
    LONGS_EQUAL((uint8)(x + 1), p.classification);
    LONGS_EQUAL(0x05, p.classificationFlags);  // Synthetic|Withheld, 全部PDRF
    LONGS_EQUAL(1, p.returnNumber);
    LONGS_EQUAL(1, p.numberOfReturns);
    LONGS_EQUAL(7, p.pointSourceID);
    LONGS_EQUAL(1, p.scanDirectionFlag);
    LONGS_EQUAL(9, p.userData);
    // GPS时间: PDRF 1/3/4/5/6-10
    if (fmt == 1 || fmt == 3 || fmt == 4 || fmt == 5 || fmt >= 6) {
        DOUBLES_EQUAL(100000.5 + x, p.gpstime, 1e-6);
    }
    // RGB: PDRF 2/3/5/7/8/10
    if (fmt == 2 || fmt == 3 || fmt == 5 || fmt == 7 || fmt == 8 ||
        fmt == 10) {
        LONGS_EQUAL((uint16)(x * 10), p.r);
        LONGS_EQUAL((uint16)(x * 20), p.g);
        LONGS_EQUAL((uint16)(x * 30), p.b);
    }
    // NIR: PDRF 8/10
    if (fmt == 8 || fmt == 10) {
        LONGS_EQUAL((uint16)(x * 40), p.nir);
    }
    // 扫描角: PDRF 0-5 用 scanAngleRank, 6-10 用 scanAngle
    if (fmt <= 5) {
        LONGS_EQUAL((sint8)x, p.scanAngleRank);
    } else {
        LONGS_EQUAL((sint16)(x * 100), p.scanAngle);
        LONGS_EQUAL(2, p.scannerChannel);
    }
    // 波形元数据: PDRF 4/5/9/10
    if (fmt == 4 || fmt == 5 || fmt == 9 || fmt == 10) {
        LONGS_EQUAL(3, p.wavePacketDescriptorIndex);
        LONGS_EQUAL(1024 + (uint64)(x * 1000),
                    p.byteOffsetToWaveformData);
        LONGS_EQUAL(256, p.waveformPacketSize);
        DOUBLES_EQUAL(12.5f, p.returnPointWaveformLocation, 1e-6);
        DOUBLES_EQUAL(0.1f, p.dx, 1e-6);
    }
}

struct VersionFormatCase {
    uint8 versionMinor;
    PointDataFormat format;
    uint8 pdrf;
};

// 覆盖 1.2~1.5 与全部 PDRF 的写读往返组合
const VersionFormatCase kRoundTripCases[] = {
    {2, PointDataFormat::XYZI, 0},
    {2, PointDataFormat::XYZIT, 1},
    {2, PointDataFormat::XYZIRGB, 2},
    {2, PointDataFormat::XYZIRGBT, 3},
    {3, PointDataFormat::XYZIT, 1},
    {3, PointDataFormat::XYZIRGBT, 3},
    {3, PointDataFormat::XYZIT_WAVE, 4},
    {3, PointDataFormat::XYZIRGBT_WAVE, 5},
    {4, PointDataFormat::XYZI, 0},
    {4, PointDataFormat::XYZIT, 1},
    {4, PointDataFormat::XYZIRGB, 2},
    {4, PointDataFormat::XYZIRGBT, 3},
    {4, PointDataFormat::XYZIT_WAVE, 4},
    {4, PointDataFormat::XYZIRGBT_WAVE, 5},
    {4, PointDataFormat::XYZIT16, 6},
    {4, PointDataFormat::XYZIRGB16, 7},
    {4, PointDataFormat::XYZIRGBN16, 8},
    {4, PointDataFormat::XYZIT16_WAVE, 9},
    {4, PointDataFormat::XYZIRGBN16_WAVE, 10},
    {5, PointDataFormat::XYZIT16, 6},
    {5, PointDataFormat::XYZIRGB16, 7},
    {5, PointDataFormat::XYZIRGBN16, 8},
    {5, PointDataFormat::XYZIT16_WAVE, 9},
    {5, PointDataFormat::XYZIRGBN16_WAVE, 10},
};
const int kRoundTripCaseNum =
    sizeof(kRoundTripCases) / sizeof(kRoundTripCases[0]);
}  // namespace

//===========================================================================
// LasHeaderInit
//===========================================================================
TEST(HeaderInit, DefaultVersion) {
    LasHeader h;
    LasHeaderInit(&h, PointDataFormat::XYZIRGBT);
    CHECK(strncmp(h.signature, "LASF", 4) == 0);
    LONGS_EQUAL(1, h.versionMajor);
    LONGS_EQUAL(2, h.versionMinor);
    LONGS_EQUAL(kLasHeaderSize12, h.headerSize);
    LONGS_EQUAL(3, h.pointDataFormatID);
    LONGS_EQUAL(34, h.pointDataRecordLength);
    DOUBLES_EQUAL(0.001, h.xScaleFactor, 1e-9);
}

TEST(HeaderInit, VersionHeaderSize) {
    LasHeader h;
    LasHeaderInit(&h, PointDataFormat::XYZIT, 1, 2);
    LONGS_EQUAL(kLasHeaderSize12, h.headerSize);
    LasHeaderInit(&h, PointDataFormat::XYZIT, 1, 3);
    LONGS_EQUAL(kLasHeaderSize13, h.headerSize);
    LasHeaderInit(&h, PointDataFormat::XYZIT16, 1, 4);
    LONGS_EQUAL(kLasHeaderSize14, h.headerSize);
    LasHeaderInit(&h, PointDataFormat::XYZIT16, 1, 5);
    LONGS_EQUAL(kLasHeaderSize15, h.headerSize);
}

TEST(HeaderInit, AllPointDataLength) {
    const uint16 expect[11] = {20, 28, 26, 34, 57, 63, 30, 36, 38, 59, 67};
    for (int i = 0; i < 11; i++) {
        LONGS_EQUAL(expect[i], kPointDataLength[i]);
        LasHeader h;
        LasHeaderInit(&h, static_cast<PointDataFormat>(i));
        LONGS_EQUAL(expect[i], h.pointDataRecordLength);
        LONGS_EQUAL(i, h.pointDataFormatID);
    }
}

//===========================================================================
// 写读往返(全版本 x 全PDRF)
//===========================================================================
TEST(RoundTrip, AllVersionPdrf) {
    for (int i = 0; i < kRoundTripCaseNum; i++) {
        const VersionFormatCase& c = kRoundTripCases[i];
        char name[64];
        snprintf(name, sizeof(name), "v%d_pdrf%d", c.versionMinor, c.pdrf);
        std::string path = testPath(name);

        LasHeader h;
        LasHeaderInit(&h, c.format, 1, c.versionMinor);
        h.xOffset = 100.0;
        h.yOffset = 200.0;
        h.zOffset = 300.0;

        LasWriter w;
        CHECK(w.open(h, path));
        int total = (c.pdrf == 0) ? 5 : 3;
        for (int k = 0; k < total; k++) {
            LasPoint p{};
            fillPoint(p, (double)(k + 1));
            CHECK(w.writePoint(p));
        }
        w.close();

        LasReader r;
        CHECK(r.open(path));
        const LasHeader& rh = r.header();
        LONGS_EQUAL(1, rh.versionMajor);
        LONGS_EQUAL(c.versionMinor, rh.versionMinor);
        uint16 expectSize = (c.versionMinor == 3)   ? kLasHeaderSize13
                            : (c.versionMinor == 4) ? kLasHeaderSize14
                            : (c.versionMinor == 5) ? kLasHeaderSize15
                                                    : kLasHeaderSize12;
        LONGS_EQUAL(expectSize, rh.headerSize);
        LONGS_EQUAL(c.pdrf, rh.pointDataFormatID);
        LONGS_EQUAL(kPointDataLength[c.pdrf], rh.pointDataRecordLength);
        LONGS_EQUAL((uint64)total, rh.numberOfPointRecords);
        LONGS_EQUAL((uint64)total, rh.numberOfPointsByReturn[0]);
        if (c.versionMinor >= 4) {
            // 32位Legacy字段与64位同步
            LONGS_EQUAL((uint32)total, rh.legacyNumberOfPointRecords);
        }
        // 坐标范围(实际坐标)
        DOUBLES_EQUAL((double)total + rh.xOffset, rh.xMax, 1e-6);
        DOUBLES_EQUAL(1.0 + rh.xOffset, rh.xMin, 1e-6);

        LasPoint p{};
        int n = 0;
        while (r.readPoint(p)) {
            checkPoint(result_, name_, p, (double)(n + 1), c.pdrf);
            n++;
        }
        LONGS_EQUAL(total, n);
        r.close();
        remove(path.c_str());
    }
}

//===========================================================================
// 写读: 多回波计数
//===========================================================================
TEST(WriteRead, MultiReturnCount) {
    std::string path = testPath("multireturn");
    LasHeader h;
    LasHeaderInit(&h, PointDataFormat::XYZIT16, 1, 4);
    LasWriter w;
    CHECK(w.open(h, path));
    for (int i = 1; i <= 3; i++) {
        LasPoint p{};
        fillPoint(p, (double)i);
        p.returnNumber = (uint8)i;
        p.numberOfReturns = 3;
        CHECK(w.writePoint(p));
    }
    w.close();

    LasReader r;
    CHECK(r.open(path));
    const LasHeader& rh = r.header();
    LONGS_EQUAL(3, rh.numberOfPointRecords);
    for (int i = 0; i < 3; i++) {
        LONGS_EQUAL(1, rh.numberOfPointsByReturn[i]);
    }
    LasPoint p{};
    int n = 0;
    while (r.readPoint(p)) {
        LONGS_EQUAL(n + 1, p.returnNumber);
        LONGS_EQUAL(3, p.numberOfReturns);
        n++;
    }
    LONGS_EQUAL(3, n);
    r.close();
    remove(path.c_str());
}

//===========================================================================
// 写读: 空文件(0个点)
//===========================================================================
TEST(WriteRead, EmptyFile) {
    std::string path = testPath("empty");
    LasHeader h;
    LasHeaderInit(&h, PointDataFormat::XYZI);
    LasWriter w;
    CHECK(w.open(h, path));
    w.close();

    LasReader r;
    CHECK(r.open(path));
    const LasHeader& rh = r.header();
    LONGS_EQUAL(0, rh.numberOfPointRecords);
    LasPoint p{};
    CHECK(!r.readPoint(p));  // 无点可读
    r.close();
    remove(path.c_str());
}

//===========================================================================
// 写读: LAS 1.5 GPS时间范围
//===========================================================================
TEST(WriteRead, GpsTimeRange) {
    std::string path = testPath("gpsrange");
    LasHeader h;
    LasHeaderInit(&h, PointDataFormat::XYZIT16, 1, 5);
    LasWriter w;
    CHECK(w.open(h, path));
    for (int i = 1; i <= 3; i++) {
        LasPoint p{};
        fillPoint(p, (double)i);
        CHECK(w.writePoint(p));
    }
    w.close();

    LasReader r;
    CHECK(r.open(path));
    const LasHeader& rh = r.header();
    DOUBLES_EQUAL(100000.5 + 3, rh.maxGpsTime, 1e-6);
    DOUBLES_EQUAL(100001.5, rh.minGpsTime, 1e-6);
    r.close();
    remove(path.c_str());
}

//===========================================================================
// 非法输入: 版本与格式不匹配
//===========================================================================
TEST(InvalidInput, FormatNotAllowedInVersion) {
    std::string path = testPath("badfmt");
    // LAS 1.2 不允许 PDRF 4
    LasHeader h12;
    LasHeaderInit(&h12, PointDataFormat::XYZIT_WAVE, 1, 2);
    LasWriter w1;
    CHECK(!w1.open(h12, path));
    // LAS 1.5 不允许 PDRF 3
    LasHeader h15;
    LasHeaderInit(&h15, PointDataFormat::XYZIRGBT, 1, 5);
    LasWriter w2;
    CHECK(!w2.open(h15, path));
    // LAS 1.3 不允许 PDRF 6
    LasHeader h13;
    LasHeaderInit(&h13, PointDataFormat::XYZIT16, 1, 3);
    LasWriter w3;
    CHECK(!w3.open(h13, path));
}

//===========================================================================
// 非法输入: 签名错误
//===========================================================================
TEST(InvalidInput, BadSignature) {
    std::string path = testPath("badsig");
    FILE* fp = fopen(path.c_str(), "wb");
    CHECK(fp != NULL);
    const char data[227] = {0};
    fwrite(data, 1, sizeof(data), fp);
    fclose(fp);

    LasReader r;
    CHECK(!r.open(path));  // 签名不是"LASF",应打开失败
    remove(path.c_str());
}

int main() {
    TestResult tr;
    TestRegistry::runAllTests(tr);
    return 0;
}
