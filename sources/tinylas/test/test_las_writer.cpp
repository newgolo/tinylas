/******************************************************************************
 * tinylas 立方体点云写入程序
 * 分别以 LAS 1.2/1.3/1.4/1.5 创建长宽高为1米的立方体点云文件:
 *   map_v12.las / map_v13.las / map_v14.las / map_v15.las
 * 文件输出到当前工作目录,写完后读回验证。
 ******************************************************************************/
#include <appkit/basetype.h>
#include <appkit/tracer.h>
#include <tinylas/tinylas.h>

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

using namespace appkit;  // NOLINT
using namespace tinylas; // NOLINT

namespace {
// 立方体坐标采样: 长宽高各1米,密度1cm -> 101x101x101 = 1030301点
const double kCubeStep = 0.01;  // 1cm
const int kCubeGrid = 101;      // 0 ~ 1.00米, 共101个采样点
const int kCubePoints = kCubeGrid * kCubeGrid * kCubeGrid;  // 1030301

// 生成立方体点: 8顶点 + 6面中心 + 12边中点(0~1米范围)
void fillCubePoint(LasPoint& p, double x, double y, double z) {
    memset(&p, 0, sizeof(p));
    p.x = x;
    p.y = y;
    p.z = z;
    p.intensity = 100;
    p.r = (uint16)(x * 255);
    p.g = (uint16)(y * 255);
    p.b = (uint16)(z * 255);
    p.nir = 128;
    p.gpstime = 100000.0;
    p.classification = 2;  // ground
    p.returnNumber = 1;
    p.numberOfReturns = 1;
    p.scanAngle = 0;
    p.scanAngleRank = 0;
    p.pointSourceID = 1;
    p.wavePacketDescriptorIndex = 0;
}

// 写立方体点云文件
bool writeCube(const std::string& path, uint8 versionMinor,
               PointDataFormat format) {
    LasHeader h;
    LasHeaderInit(&h, format, 1, versionMinor);
    h.creationDay = 1;
    h.creationYear = 2026;
    memcpy(h.systemIdentifier, "tinylas", 8);
    memcpy(h.generatingSoftware, "tinylas test_las_writer", 24);

    LasWriter w;
    if (!w.open(h, path)) {
        TRACE_ERR("open writer(%s) failed!", path.c_str());
        return false;
    }
    for (int ix = 0; ix < kCubeGrid; ix++) {
        for (int iy = 0; iy < kCubeGrid; iy++) {
            for (int iz = 0; iz < kCubeGrid; iz++) {
                LasPoint p{};
                fillCubePoint(p, ix * kCubeStep, iy * kCubeStep,
                              iz * kCubeStep);
                if (!w.writePoint(p)) {
                    TRACE_ERR("write point to(%s) failed!", path.c_str());
                    return false;
                }
            }
        }
    }
    w.close();
    return true;
}

// 读回验证: 返回是否验证通过
bool verifyCube(const std::string& path, uint8 versionMinor, uint8 pdrf) {
    LasReader r;
    if (!r.open(path)) {
        TRACE_ERR("open reader(%s) failed!", path.c_str());
        return false;
    }
    const LasHeader& h = r.header();
    bool ok = (h.versionMajor == 1 && h.versionMinor == versionMinor &&
               h.pointDataFormatID == pdrf &&
               h.numberOfPointRecords == kCubePoints);
    if (ok) {
        // 遍历全部点, 统计实际范围
        double mn[3] = {1e9, 1e9, 1e9};
        double mx[3] = {-1e9, -1e9, -1e9};
        uint64 n = 0;
        LasPoint p{};
        while (r.readPoint(p)) {
            mn[0] = MIN(mn[0], p.x);
            mx[0] = MAX(mx[0], p.x);
            mn[1] = MIN(mn[1], p.y);
            mx[1] = MAX(mx[1], p.y);
            mn[2] = MIN(mn[2], p.z);
            mx[2] = MAX(mx[2], p.z);
            n++;
        }
        ok = (n == kCubePoints && mn[0] >= 0.0 && mx[0] <= 1.0 &&
              mn[1] >= 0.0 && mx[1] <= 1.0 && mn[2] >= 0.0 && mx[2] <= 1.0);
        if (ok) {
            TRACE_INFO(
                "%s verify ok, ver: %d.%d, format: %d, points: %llu, "
                "range x[%.3f~%.3f] y[%.3f~%.3f] z[%.3f~%.3f]",
                path.c_str(), h.versionMajor, h.versionMinor,
                h.pointDataFormatID, CAST_U64(h.numberOfPointRecords),
                mn[0], mx[0], mn[1], mx[1], mn[2], mx[2]);
        }
    }
    if (!ok) {
        TRACE_ERR("%s verify failed, points: %llu, format: %d!",
                  path.c_str(), CAST_U64(h.numberOfPointRecords),
                  h.pointDataFormatID);
    }
    r.close();
    return ok;
}
}  // namespace

int main(int argc, char** argv) {
    Tracer::getInstance().setLevel(TRACE_LEVEL_INFO);
    Tracer::getInstance().addSink(std::make_shared<STDSink>()).start();

    std::string workDir = ".";
    if (argc > 1) {
        workDir = argv[1];  // 可选: 指定输出目录
    }

    struct MapCase {
        const char* name;
        uint8 versionMinor;
        PointDataFormat format;
        uint8 pdrf;
    };
    const MapCase kCases[] = {
        {"map_v12.las", 2, PointDataFormat::XYZIRGBT, 3},
        {"map_v13.las", 3, PointDataFormat::XYZIRGBT_WAVE, 5},
        {"map_v14.las", 4, PointDataFormat::XYZIRGBN16, 8},
        {"map_v15.las", 5, PointDataFormat::XYZIRGBN16_WAVE, 10},
    };

    int failed = 0;
    for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); i++) {
        const MapCase& c = kCases[i];
        std::string path = workDir + "/" + c.name;
        if (!writeCube(path, c.versionMinor, c.format)) {
            failed++;
            continue;
        }
        if (!verifyCube(path, c.versionMinor, c.pdrf)) {
            failed++;
        }
    }

    if (failed == 0) {
        TRACE_INFO("all map files written ok, output dir: %s",
                   workDir.c_str());
        return RC_OK;
    }
    TRACE_ERR("%d map file(s) failed!", failed);
    return RC_ERROR;
}
