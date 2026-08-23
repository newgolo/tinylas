# tinylas

A lightweight LAS point cloud read/write library supporting the full ASPRS LAS specification **1.2 ~ 1.5** with all point data record formats (PDRF 0-10).

## Key Feature: Write I/O Efficiency (vs liblas)

The core improvement of tinylas is **write I/O efficiency**. LAS point records are small (20~67 bytes); writing them one by one directly to disk for millions of points produces a flood of small writes and frequent system calls. tinylas aggregates small writes through a **write buffer**:

- `LasWriter::open()` configures a **16MB write buffer** by default (appkit `File::setWMBuffer`); point records are accumulated in memory and flushed to disk only when the buffer is full
- Periodic header updates while writing (point count/range/GPS time) also go through the same buffer, avoiding frequent header rewrites
- Measured (1cm grid cube, ~1.03M points ≈ 69MB, PDRF 10):

| Write method | write() syscalls | Note |
|---|---|---|
| 16MB write buffer (default) | **11** | ~1500x fewer |
| No buffer (point-by-point) | 16,855 | similar to liblas per-point writes |

> The buffer size can be adjusted via `LasWriter::open(header, path, chunkSize)` (must be 4K aligned).

## Supported Formats

| LAS Version | Header Size | Point Formats (PDRF) |
|---|---|---|
| 1.2 | 227 B | 0-3 |
| 1.3 | 235 B | 0-5 (4/5 include waveform metadata) |
| 1.4 | 375 B | 0-10 (6-10 are the new 64-bit formats) |
| 1.5 | 393 B | 6-10 |

- Point record lengths: 20/28/26/34/57/63/30/36/38/59/67 bytes
- Waveform payloads (waveform data packets) are not parsed; waveform metadata fields (descriptor index/offset/size/parametric equation) are read/written as-is
- LAS 1.4/1.5 32-bit Legacy fields are kept in sync with the 64-bit fields automatically; files with more than UINT32_MAX points are handled correctly
- LAS 1.5 Max/Min GPS Time and Time Offset are maintained automatically
- Classification semantics are unified across all PDRFs: classification value (low 5 bits for 0-5, 8 bits for 6-10) + `classificationFlags` for flag bits

## Directory Layout

```
├── CMakeLists.txt           # top-level build
├── cmake/                   # cmake modules
├── docs/                    # ASPRS LAS spec documents (1.2~1.5)
├── sources/
│   ├── appkit/              # base library (File/Tracer/cppunit etc.)
│   ├── third_party/         # dimcli (command line parsing, test only)
│   └── tinylas/             # tinylas library
│       ├── inc/tinylas/     # tinylas.h
│       ├── src/tinylas.cpp
│       └── test/            # test programs
└── xbuild/                  # build scripts and outputs
```

## Building

### Linux

```bash
./xbuild/build.sh            # build, install and pack to xbuild/linux-amd64/tinylas.tar.gz
# optional argument: custom package name
./xbuild/build.sh myname
```

Outputs are placed under `xbuild/linux-amd64/install/`:

```
install/
├── bin/         # test_las_reader / test_tinylas / test_las_writer
├── include/     # tinylas/tinylas.h, appkit/*.h
└── lib/         # libtinylas.a, libappkit.a
```

### Windows

```bat
xbuild\build.cmd              # output xbuild\win64-amd64\tinylas.tar.gz
```

### Docker

```bash
./docker_cmd.sh xbuild        # build inside container (project name defaults to tinylas)
```

## Usage

### 1. Read a LAS file (supports 1.2~1.5)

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
    // Coordinates (scaled; actual coordinate = value + header offset)
    // pt.x, pt.y, pt.z
    // Intensity/color: pt.intensity, pt.r/g/b, pt.nir
    // Time: pt.gpstime
    // Classification: pt.classification, pt.classificationFlags
    // Returns: pt.returnNumber, pt.numberOfReturns
    // Scan: pt.scanAngle (6-10) / pt.scanAngleRank (0-5), pt.scannerChannel
    // Waveform metadata (4/5/9/10): pt.wavePacketDescriptorIndex etc.
}
```

### 2. Write a LAS file

```cpp
tinylas::LasHeader header;
// LAS 1.2, PDRF 3
tinylas::LasHeaderInit(&header, tinylas::PointDataFormat::XYZIRGBT);
// or specify version: LAS 1.4, PDRF 6
tinylas::LasHeaderInit(&header, tinylas::PointDataFormat::XYZIT16, 1, 4);

tinylas::LasWriter writer;
if (!writer.open(header, "output.las")) {
    return RC_ERROR;
}
tinylas::LasPoint pt{};
pt.x = 100.0; pt.y = 200.0; pt.z = 300.0;  // scaled coordinates
pt.intensity = 100;
pt.classification = 2;  // ground
writer.writePoint(pt);
writer.close();  // automatically updates point count/range/GPS time range
```

### 3. Point Format Enum (PointDataFormat)

| Enum | PDRF | Description |
|---|---|---|
| XYZI | 0 | X/Y/Z + Intensity |
| XYZIT | 1 | + GPS Time |
| XYZIRGB | 2 | + RGB |
| XYZIRGBT | 3 | + RGB + GPS Time |
| XYZIT_WAVE | 4 | + waveform metadata (1.3+) |
| XYZIRGBT_WAVE | 5 | + RGB + GPS + waveform (1.3+) |
| XYZIT16 | 6 | 16-bit scan angle / 15 returns / 256 classes (1.4+) |
| XYZIRGB16 | 7 | + RGB (1.4+) |
| XYZIRGBN16 | 8 | + RGB + NIR (1.4+) |
| XYZIT16_WAVE | 9 | + waveform metadata (1.4+) |
| XYZIRGBN16_WAVE | 10 | + RGB + NIR + waveform (1.4+) |

## Testing

Test programs are installed to `xbuild/linux-amd64/install/bin/`:

```bash
# 1. cppunit unit tests (round-trip across all versions x all PDRFs)
./test_tinylas

# 2. Cube point cloud writer (generates map_v12~v15.las in the target dir,
#    1m cube, 1cm density, ~1.03M points)
./test_las_writer [output_dir]

# 3. Command line reader (supports all versions, -n 0 prints header only)
./test_las_reader -f xxx.las [-n nums] [-s start] [-d level]

# Examples
./test_las_reader -f sources/tinylas/test/map_v15.las     # header only
./test_las_reader -f xxx.las -n 1000                      # header + first 1000 points
```

## Dependencies

- **appkit** (bundled in sources/): File/Tracer etc. + cppunit test framework
- **dimcli** (bundled third_party): command line parsing for test programs only
- No other external dependencies

## Spec References

The official ASPRS LAS spec documents are under docs/:

- `asprs_las_format_v12.md` / `.pdf`
- `asprs_las_format_v13.md` / `.pdf`
- `asprs_las_format_v14.md` / `.pdf`
- `asprs_las_format_v15.md` / `.pdf`

## License

Released under the [MIT License](LICENSE).

Copyright (c) 2026 tinylas contributors

## Chinese Version

A Chinese version of this document is available at [README_zh.md](README_zh.md).
