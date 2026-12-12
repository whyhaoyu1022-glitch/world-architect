# 项目清单 v1

项目是扩展名为 `.wproj` 的目录，清单是其中的 UTF-8 JSON 对象 `project.json`。首轮存储接口负责目录和清单，应用版本与清单格式版本各自独立。可用 [手写样例](../../tests/testdata/project-manifest-v1.json) 验证字段。

| 根字段 | 类型与约束 |
| --- | --- |
| `schema_version` | JSON 整数值 `1`，独立的清单格式版本。 |
| `app_version` | 非空字符串，记录调用方提供的应用版本。 |
| `project_id` | 非空 UUID，使用无花括号的连字符形式。读取接受大小写，保存用小写。 |
| `name` | 非空项目名称，保留 Unicode 字符。 |
| `planet` | 包含下表字段的星球对象。 |

| 星球字段 | 类型与约束 |
| --- | --- |
| `planet_id` | 星球自身的非空 UUID，格式与 `project_id` 相同。 |
| `name` | 非空星球名称。 |
| `shape_type` | `sphere` 或 `oblate_spheroid`。 |
| `semi_major_axis_m` | 有限正数，表示球体半径或椭球长半轴，单位为米。 |
| `inverse_flattening` | 球体为 `0`，扁椭球为大于 `1` 的有限数。 |
| `angular_unit` | `degree`。 |
| `linear_unit` | `meter`。 |
| `vertical_datum_id` | 非空垂直基准标识。 |
| `sea_level_height_m` | 相对于显式垂直基准的有限高程值，单位为米。 |
| `crs_definition` | 非空 WKT2 文本，按字符串原值读写。本轮的校验只检查类型及非空。 |
| `created_by_template` | 可选非空字符串。缺省时省略；存在时保留原值。 |

`earthLikePlanet` 使用调用方提供的星球 UUID，默认长半轴为 `6378137` 米，扁率倒数为 `298.257223563`。其模板标识为 `earth_like`，垂直基准标识为 `wgs84_ellipsoid`，初始海平面为该基准下的零高程。自定义星球的基准和 WKT2 完全由调用方提供。

## 读取、更新与错误

同版本下，模型读取已知字段。更新已存在的有效 v1 清单时，保留根对象和 `planet` 中未知成员的 JSON 值。移除可选模板标识会删除该已知字段。成功保存可以改变 JSON 的空白和键顺序。

本项目的首个受支持格式是 v1。读取与保存均明确拒绝缺失版本、版本字段类型错误、其他版本及损坏清单，并保留原始文件。已有清单必须先通过 v1 校验才能更新。符号链接形式的 `project.json` 会被拒绝，清单使用项目目录内的普通文件。

保存通过同目录临时文件和 `QSaveFile::commit()` 原子替换，直接写入回退关闭。协作写入者通过临时的 `project.json.lock` 串行保存；锁定期间的再次保存返回 `busy`，可在释放后重试。提交失败保留原有清单字节。该接口处理单个项目清单更新。

| 错误 | 含义 |
| --- | --- |
| `invalidContainer` | 路径缺少 `.wproj` 后缀。 |
| `readFailed` | 清单缺失、文件类型不符合要求或读取失败。 |
| `invalidJson` | 文件无法解析为根 JSON 对象。 |
| `missingField`、`invalidFieldType`、`invalidFieldValue` | 已知字段缺失、类型不符或取值无效。错误中的 `field` 指明字段，例如 `planet.inverse_flattening`。 |
| `unsupportedSchema` | 提供了 v1 之外的整数版本。 `field` 为 `schema_version`。 |
| `projectIdMismatch` | 已有 v1 清单的项目 UUID 与传入项目不同。保存失败，`field` 为 `project_id`，原清单字节保持不变。 |
| `busy` | 另一个协作写入者正在保存同一清单。 |
| `writeFailed`、`commitFailed` | 创建目录、锁文件或暂存写入失败，或最后提交失败。 |

## 自动备份

更新有效清单时，保存器在同一写入锁内将上一版字节原样写入 `backups/<UTC 时间戳>-<随机后缀>.wproj/project.json`，随后才替换主清单。备份目录可以用清单读取接口独立打开。初次保存和内容未变化的保存不创建备份。备份失败时主清单保持原样，错误的 `field` 为 `backups`。自动备份仅包含清单，快照不会自动删除。

## 调用示例

```cpp
const QString directory = QStringLiteral("新世界.wproj");
const world_architect::domain::ProjectManifest manifest{
    .id = QUuid::createUuid(),
    .name = QStringLiteral("新世界"),
    .applicationVersion = QStringLiteral("0.1.0-alpha"),
    .planet = world_architect::domain::earthLikePlanet(QUuid::createUuid()),
};
const auto saveError = world_architect::storage::saveProjectManifest(directory, manifest);
if (!saveError) {
    const auto reopened = world_architect::storage::loadProjectManifest(directory);
    // reopened 持有 ProjectManifest 或 ManifestError。
}
```

完整 Windows Release 流程与清单专项命令见 [构建与测试](../development/build-and-test.md)。
