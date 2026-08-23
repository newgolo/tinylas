# tinylas

**[English](README.md) | [简体中文](README_zh.md)**

轻量级 LAS 点云文件读写库,支持 ASPRS LAS 规范 **1.2 ~ 1.5** 全版本、全点格式(PDRF 0-10)。

## 设计特点: IO 写入效率(相比 liblas)

tinylas 的核心改进点是 **写 IO 效率**。LAS 点记录很小(20~67 字节),若逐点直接写盘,百万级点云会产生海量小写入、频繁系统调用。tinylas 通过 **写内存缓冲(write buffer)** 聚合小写入:

- `LasWriter::open()` 默认配置 **16MB 写缓冲**(appkit `File::setWMBuffer`),点记录先聚合到内存缓冲,缓冲满才一次性落盘
- 写点过程中 header 的周期性更新(点数/范围/GPS 时间)也在缓冲内完成,避免频繁回写文件头
- 实测(1cm 密度立方体,103 万点 ≈ 69MB,PDRF 10):

| 写入方式 | write() 系统调用次数 | 说明 |
|---|---|---|
| 16MB 写缓冲(默认) | **11 次** | 约 1500 倍减少 |
| 无缓冲(逐点写入) | 16,855 次 | 类似 liblas 逐点写行为 |

> 缓冲大小可通过 `LasWriter::open(header, path, chunkSize)` 调整(需 4K 对齐)。

## 支持的格式

| LAS 版本 | Header 大小 | 支持的点格式(PDRF) |
|---|---|---|
| 1.2 | 227 B | 0-3 |
| 1.3 | 235 B | 0-5(4/5 含波形元数据) |
| 1.4 | 375 B | 0-10(6-10 为 64 位新格式) |
| 1.5 | 393 B | 6-10 |

- 点记录长度:20/28/26/34/57/63/30/36/38/59/67 字节
- 波形内容(波形数据包)不解析,波形元数据字段(描述符索引/偏移/大小/参数方程)原样读写
- LAS 1.4/1.5 的 32 位 Legacy 字段与 64 位字段自动同步,点数超过 UINT32_MAX 也能正确读写
- LAS 1.5 的 Max/Min GPS Time、Time Offset 自动维护
- 分类字段在所有 PDRF 下语义统一:低 5 位(0-5)/8 位(6-10)分类值 + `classificationFlags` 标志位

## 目录结构

```
├── CMakeLists.txt           # 顶层构建
├── cmake/                   # cmake 公共模块
├── docs/                    # ASPRS LAS 规范文档(1.2~1.5)
├── sources/
│   ├── appkit/              # 基础库(File/Tracer/cppunit 等)
│   ├── third_party/         # dimcli(命令行解析,测试用)
│   └── tinylas/             # tinylas 库源码
│       ├── inc/tinylas/     # tinylas.h
│       ├── src/tinylas.cpp
│       └── test/            # 测试程序
└── xbuild/                  # 构建脚本与输出
```

## 构建

### Linux

```bash
./xbuild/build.sh            # 构建、安装并打包为 xbuild/linux-amd64/tinylas.tar.gz
# 可选参数: 自定义包名
./xbuild/build.sh myname
```

产物位于 `xbuild/linux-amd64/install/`:

```
install/
├── bin/         # test_las_reader / test_tinylas / test_las_writer
├── include/     # tinylas/tinylas.h, appkit/*.h
└── lib/         # libtinylas.a, libappkit.a
```

### Windows

```bat
xbuild\build.cmd              # 输出 xbuild\win64-amd64\tinylas.tar.gz
```

### Docker

```bash
./docker_cmd.sh xbuild        # 容器内构建(默认工程名 tinylas)
```

## 使用教程

### 1. 读取 LAS 文件(支持 1.2~1.5)

```cpp
#include <tinylas/tinylas.h>

tinylas::LasReader reader;
if (!reader.open("input.las")) {
    return RC_ERROR;
}
const tinylas::LasHeader& h = reader.header();
TRACE_INFO("version: %d.%d, points: %llu, format: %d",
           h.versionMajor, h.versionMinor,
           CAST_U64(h.numberOfPointRecords), h.pointDataFormatID);

tinylas::LasPoint pt;
while (reader.readPoint(pt)) {
    // 坐标(缩放后,实际坐标 = 值 + header offset)
    // pt.x, pt.y, pt.z
    // 强度/颜色: pt.intensity, pt.r/g/b, pt.nir
    // 时间: pt.gpstime
    // 分类: pt.classification, pt.classificationFlags
    // 回波: pt.returnNumber, pt.numberOfReturns
    // 扫描: pt.scanAngle(6-10) / pt.scanAngleRank(0-5), pt.scannerChannel
    // 波形元数据(4/5/9/10): pt.wavePacketDescriptorIndex 等
}
```

### 2. 写入 LAS 文件

```cpp
tinylas::LasHeader header;
// LAS 1.2, PDRF 3
tinylas::LasHeaderInit(&header, tinylas::PointDataFormat::XYZIRGBT);
// 或指定版本: LAS 1.4, PDRF 6
tinylas::LasHeaderInit(&header, tinylas::PointDataFormat::XYZIT16, 1, 4);

tinylas::LasWriter writer;
if (!writer.open(header, "output.las")) {
    return RC_ERROR;
}
tinylas::LasPoint pt{};
pt.x = 100.0; pt.y = 200.0; pt.z = 300.0;  // 缩放后坐标
pt.intensity = 100;
pt.classification = 2;  // ground
writer.writePoint(pt);
writer.close();  // 自动更新点数/坐标范围/GPS时间范围
```

### 3. 点格式枚举(PointDataFormat)

| 枚举 | PDRF | 说明 |
|---|---|---|
| XYZI | 0 | X/Y/Z + Intensity |
| XYZIT | 1 | + GPS Time |
| XYZIRGB | 2 | + RGB |
| XYZIRGBT | 3 | + RGB + GPS Time |
| XYZIT_WAVE | 4 | + 波形元数据(1.3+) |
| XYZIRGBT_WAVE | 5 | + RGB + GPS + 波形(1.3+) |
| XYZIT16 | 6 | 16 位扫描角/15 次回波/256 类(1.4+) |
| XYZIRGB16 | 7 | + RGB(1.4+) |
| XYZIRGBN16 | 8 | + RGB + NIR(1.4+) |
| XYZIT16_WAVE | 9 | + 波形元数据(1.4+) |
| XYZIRGBN16_WAVE | 10 | + RGB + NIR + 波形(1.4+) |

## 测试

构建后测试程序位于 `xbuild/linux-amd64/install/bin/`:

```bash
# 1. cppunit 单元测试(全版本 x 全PDRF 读写往返)
./test_tinylas

# 2. 立方体点云写入(在目标目录下生成 map_v12~v15.las,1米立方体,1cm密度,约103万点)
./test_las_writer [output_dir]

# 3. 命令行读取工具(支持所有版本, -n 0 只打印文件头)
./test_las_reader -f xxx.las [-n nums] [-s start] [-d level]

# 读取示例
./test_las_reader -f sources/tinylas/test/map_v15.las     # 只打印文件头
./test_las_reader -f xxx.las -n 1000                      # 打印文件头 + 前1000个点
```

## 依赖

- **appkit**(仓库内置):File/Tracer 等基础能力 + cppunit 测试框架
- **dimcli**(仓库内置 third_party):仅测试程序参数解析使用
- 无其他外部依赖

## 规范参考

docs/ 目录下包含 ASPRS 官方 LAS 规范文档:

- `asprs_las_format_v12.md` / `.pdf`
- `asprs_las_format_v13.md` / `.pdf`
- `asprs_las_format_v14.md` / `.pdf`
- `asprs_las_format_v15.md` / `.pdf`

## 许可证

基于 [MIT License](LICENSE) 发布。

Copyright (c) 2026 tinylas contributors
