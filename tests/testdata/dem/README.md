# 合成 DEM 基准样例

`reference.tif` 是为 World Architect 测试手工构造的合成数据，无外部数据来源。该栅格数据按 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) 提供。

GeoTIFF 有 4 列、3 行、1 个有符号 16 位整型波段。水平 CRS 为 WGS 84（EPSG:4326），高程单位为米，缺测值为 `-9999`。西到东、北到南的原始矩阵如下。

```text
100   125     0   -9999
150   175   200     225
-20   -10    10      20
```

GDAL 仿射参数为 `(12, 0.25, 0, 55, 0, -0.5)`。列和行从零开始，像元中心的经度为 `12 + (列 + 0.5) × 0.25`，纬度为 `55 − (行 + 0.5) × 0.5`。横向分辨率为 `0.25°`，纵向分辨率为 `0.5°`，向下逐行时纬度递减。

| 列 | 行 | 经度（°） | 纬度（°） | 原始值 | 含义 |
| ---: | ---: | ---: | ---: | ---: | --- |
| 0 | 0 | 12.125 | 54.75 | 100 | 100 m |
| 2 | 0 | 12.625 | 54.75 | 0 | 有效零高程 |
| 3 | 0 | 12.875 | 54.75 | -9999 | 缺测 |
| 1 | 1 | 12.375 | 54.25 | 175 | 175 m |
| 3 | 2 | 12.875 | 53.75 | 20 | 20 m |

在仓库根目录用 GDAL 命令行独立核对。XYZ 输出包含原始的 `-9999`，`gdallocationinfo -valonly` 对缺测位置输出空值。

```sh
gdalinfo -json tests/testdata/dem/reference.tif
gdal_translate -q -of XYZ tests/testdata/dem/reference.tif /vsistdout/
gdallocationinfo -valonly -geoloc tests/testdata/dem/reference.tif 12.125 54.75
gdallocationinfo -valonly -geoloc tests/testdata/dem/reference.tif 12.625 54.75
gdallocationinfo -valonly -geoloc tests/testdata/dem/reference.tif 12.875 54.75
gdallocationinfo -valonly -geoloc tests/testdata/dem/reference.tif 12.375 54.25
gdallocationinfo -valonly -geoloc tests/testdata/dem/reference.tif 12.875 53.75
```
