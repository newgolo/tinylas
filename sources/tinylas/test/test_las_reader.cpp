#include <cstdint>
#include <iostream>
#include <string>

#include <appkit/basetype.h>
#include <appkit/tracer.h>

#include <dimcli/cli.h>

#include "tinylas/tinylas.h"

using namespace appkit;  // NOLINT

// 打印完整的LAS文件头(按版本显示全部字段)
static void printHeader(const tinylas::LasHeader& h) {
    TRACE_INFO("== LAS Header ==");
    TRACE_INFO("signature: %.4s", h.signature);
    TRACE_INFO("version: %d.%d", h.versionMajor, h.versionMinor);
    TRACE_INFO("headerSize: %u", h.headerSize);
    TRACE_INFO("sourceID: %u", h.sourceID);
    TRACE_INFO("globalEncoding: 0x%04x", h.globalEncoding);
    TRACE_INFO("projectID(GUID): %08x-%04x-%04x-"
               "%02x%02x%02x%02x%02x%02x%02x%02x",
               h.guidData1, h.guidData2, h.guidData3, h.guidData4[0],
               h.guidData4[1], h.guidData4[2], h.guidData4[3],
               h.guidData4[4], h.guidData4[5], h.guidData4[6], h.guidData4[7]);
    TRACE_INFO("systemIdentifier: %.32s", h.systemIdentifier);
    TRACE_INFO("generatingSoftware: %.32s", h.generatingSoftware);
    TRACE_INFO("creationDay: %u, creationYear: %u", h.creationDay,
               h.creationYear);
    TRACE_INFO("pointDataOffset: %u", h.pointDataOffset);
    TRACE_INFO("numberOfVLR: %u", h.numberOfVLR);
    TRACE_INFO("pointDataFormatID(PDRF): %u", h.pointDataFormatID);
    TRACE_INFO("pointDataRecordLength: %u", h.pointDataRecordLength);
    if (h.versionMinor >= 4) {
        TRACE_INFO("legacyNumberOfPointRecords: %u",
                   h.legacyNumberOfPointRecords);
    }
    TRACE_INFO("numberOfPointRecords: %llu",
               CAST_U64(h.numberOfPointRecords));
    // 各回波点数(1.4/1.5 为15槽,1.2/1.3 前5槽有效)
    std::string retStr = "[";
    for (int i = 0; i < 15; i++) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%s%llu", i ? ", " : "",
                 CAST_U64(h.numberOfPointsByReturn[i]));
        retStr += buf;
    }
    retStr += "]";
    TRACE_INFO("numberOfPointsByReturn: %s", retStr.c_str());

    TRACE_INFO("scale: (%.9f, %.9f, %.9f)", h.xScaleFactor, h.yScaleFactor,
               h.zScaleFactor);
    TRACE_INFO("offset: (%.6f, %.6f, %.6f)", h.xOffset, h.yOffset, h.zOffset);
    TRACE_INFO("max:   (%.6f, %.6f, %.6f)", h.xMax, h.yMax, h.zMax);
    TRACE_INFO("min:   (%.6f, %.6f, %.6f)", h.xMin, h.yMin, h.zMin);
    if (h.versionMinor >= 3) {
        TRACE_INFO("startOfWaveformDataPacketRecord: %llu",
                   CAST_U64(h.startOfWaveformDataPacketRecord));
    }
    if (h.versionMinor >= 4) {
        TRACE_INFO("startOfFirstEVLR: %llu, numberOfEVLRs: %u",
                   CAST_U64(h.startOfFirstEVLR), h.numberOfEVLRs);
    }
    if (h.versionMinor >= 5) {
        TRACE_INFO("maxGpsTime: %.6f, minGpsTime: %.6f, timeOffset: %u",
                   h.maxGpsTime, h.minGpsTime, h.timeOffset);
    }
}

// 打印一个点(按PDRF显示对应字段)
static void printPoint(const tinylas::LasPoint& p, uint8 pdrf) {
    TRACE_INFO("  pt(%.6f, %.6f, %.6f) intensity=%u", p.x, p.y, p.z,
               p.intensity);
    if (pdrf == 2 || pdrf == 3 || pdrf == 5 || pdrf == 7 || pdrf == 8 ||
        pdrf == 10) {
        TRACE_INFO("    rgb(%u, %u, %u)", p.r, p.g, p.b);
    }
    if (pdrf == 8 || pdrf == 10) {
        TRACE_INFO("    nir=%u", p.nir);
    }
    if (pdrf == 1 || pdrf == 3 || pdrf == 4 || pdrf == 5 || pdrf >= 6) {
        TRACE_INFO("    gpsTime=%.6f", p.gpstime);
    }
    TRACE_INFO("    classification=%u flags=0x%02x return=%u/%u sourceID=%u",
               p.classification, p.classificationFlags, p.returnNumber,
               p.numberOfReturns, p.pointSourceID);
    if (pdrf <= 5) {
        TRACE_INFO("    scanAngleRank=%d userData=%u", p.scanAngleRank,
                   p.userData);
    } else {
        TRACE_INFO("    scanAngle=%d channel=%u userData=%u", p.scanAngle,
                   p.scannerChannel, p.userData);
    }
    if (pdrf == 4 || pdrf == 5 || pdrf == 9 || pdrf == 10) {
        TRACE_INFO("    waveDescIndex=%u waveOffset=%llu waveSize=%u "
                   "waveLoc=%.3f dx/dy/dz=(%.3f, %.3f, %.3f)",
                   p.wavePacketDescriptorIndex,
                   CAST_U64(p.byteOffsetToWaveformData), p.waveformPacketSize,
                   p.returnPointWaveformLocation, p.dx, p.dy, p.dz);
    }
}

int main(int argc, char** argv) {
    Dim::Cli cli;

    // -d level: log level
    int level = TRACE_LEVEL_INFO;
    cli.opt(&level, "d level", TRACE_LEVEL_INFO).desc("Log level");
    // -f file: LAS file path
    std::string lasFile;
    cli.opt(&lasFile, "f file").desc("LAS file path (LAS 1.2 - 1.5)");
    // -n nums: number of points to read (0 = header only, no points)
    uint32 nums = 0;
    cli.opt(&nums, "n nums", 0).desc("Number of points to read (0 = header only)");
    // -s start: start point index
    uint32 start = 0;
    cli.opt(&start, "s start", 0).desc("Start point index");
    // -v: verbose output mode
    uint32 verbose = 0;
    cli.opt(&verbose, "v verbose", 0).desc("Verbose output mode");

    if (!cli.parse(argc, argv)) {
        return cli.printError(std::cerr);
    }
    UNUSED_PARAM(verbose);

    if (lasFile.empty()) {
        std::cerr << "Usage: " << argv[0]
                  << " -f las_file [-d level] [-n nums] [-s start] [-v]"
                  << std::endl;
        return RC_ERROR;
    }

    // Configure stdout logging
    Tracer::getInstance().setLevel(level);
    Tracer::getInstance().addSink(std::make_shared<STDSink>()).start();

    tinylas::LasReader lasReader;
    if (!lasReader.open(lasFile)) {
        TRACE_ERR("open las file error(%s)!", lasFile.c_str());
        return RC_ERROR;
    }

    const tinylas::LasHeader& header = lasReader.header();
    printHeader(header);
    uint8 pdrf = header.pointDataFormatID;

    // nums == 0 时不读取点云, 仅打印文件头
    if (nums > 0) {
        tinylas::LasPoint point;
        while (lasReader.readPoint(point)) {
            if (lasReader.readPoints() > start &&
                lasReader.readPoints() <= (start + nums)) {
                printPoint(point, pdrf);
            }
        }
    }
    return RC_OK;
}
