# hiview_engine (FaultLogPackPlugin) 装配说明

本目录为 hiview_engine 故障日志采集/打包插件（FAULT_LOG_PACK_ENABLE 链路）的**配置资产**。
插件代码见 `../fault_log_pack_plugin.cpp`（主插件，对应闭源根 `hiview_engine.cpp`），构建目标 `hiview_engine_small`（静态链接进 `hiview_small_exe`）。
目录结构镜像闭源 hiview_engine 插件代码仓结构：`utils/`、`engineservice/{common,event_report,log_service}/`、`config/`（后续整体开源时保持一致）。

hiview_lite 采用 lite 构建（无 `ohos_prebuilt_etc`），运行时配置由**仓内根 BUILD.gn 的
copy 目标安装**到目标设备（`hiview_listener_rule`/`fault_log_pack_config` 等，对齐
standard"配置随仓走"架构；曾由产品侧打包，已迁回本仓，见根 BUILD.gn 注释）。

## 1. 运行时配置路径总览

| 配置 | 安装路径 | 读取方 | 说明 |
|------|----------|--------|------|
| plugin_config | `/system/etc/hiview/plugin_config` | `core/hiview_platform.cpp:57` | 插件装配清单（仓内 `service/config/plugin_config`，已含 FaultLogPackPlugin 行） |
| listener_rule | `/system/etc/hiview/listener_rule/FaultLogPackPlugin` | `core/hiview_platform.cpp:458 InitPlugin` | SYS_EVENT FAULT 事件分发规则（DispatchRuleParser 解析），仓内 copy 直装本目录源文件 |
| fault.tar + fault.json | `/system/etc/hiview/fault.tar` `/system/etc/hiview/fault.json` | `LogFileManager::GetLogItems` | 故障采集模板配置（TarFileParser 解析），根 BUILD.gn action 一键生成 |
| 云配置版本 | `/data/service/el1/public/hiview/hiview_config_version` | `LogFileManager::InitConfigPath` | 可选，云端配置更新后版本更大则用 `/data/service/el1/public/hiview/` |
| 打包目录 | `/data/log/logpack/temp/` | `EngineUtils::GetLogPackTempDir` | 由产品 init cfg 创建（见 §5） |
| 打包记录库 | `/data/log/hiview/log_service/fault_log_pack_*.json` | `FaultLogPackDatabaseHelper` | JSON 文件存储（RDB→JSON 适配） |

## 2. plugin_config 装配

主 plugin_config 已由仓内 `service/config/plugin_config` 统一维护（随
`hiview_runtime_configs` copy 安装），其中已含 `FaultLogPackPlugin[]:0 static` 行——
`plugin_config_fragment.txt` 仅作格式参考，无需再向产品侧合并：

```
plugins:1
FaultLogPackPlugin[]:0 static
pipelines:0
pipelinegroups:0
```

- `FaultLogPackPlugin` 为插件注册名（`REGISTER(FaultLogPackPlugin)`，`plugin_factory.h`），
  也是 listener_rule 文件名。
- `static` 表示静态链接插件：`CreatePlugin` 直接从 `PluginFactory::GetGlobalPluginInfo` 取
  REGISTER 注册对象，无需 .so。
- 若需增删插件，直接改 `service/config/plugin_config`（须与 `hiview_small_exe` 的插件
  deps 同步），格式见 fragment 文件内注释。

## 3. listener_rule 装配

`listener_rule/FaultLogPackPlugin` 提供 FAULT 类型分发规则：

```json
{
    "types":["FAULT"]
}
```

- 安装到 `/system/etc/hiview/listener_rule/FaultLogPackPlugin`（文件名 = 插件注册名）。
- `InitPlugin` 读取该文件 → DispatchRuleParser 解析 → `AddDispatchInfo(typeList...)`。
- `DispatchInfo::Match(type, ...)` 命中 `typesInfo_` 即分发（`core/include/hiview_platform.h:138`），
  所有 FAULT 类型 SYS_EVENT 均投递到 `FaultLogPackPlugin::OnEventListeningCallback`。
- 插件内部按 `domain/eventName` 在 fault.tar 配置中过滤，无对应模板的域静默跳过（TarFileParser
  对缺失 key 不报错）。

## 4. fault.tar 配置分级与生成

### 分级原则（设计文档 4.5.4）

配置按域分级——基础维测域随包开源，其余域云端下发或按产品裁剪（small 无云端则仅保留基础域）。

**随包开源域（7 个，TELEMETRY 域随 Telemetry 功能裁剪；HIVIEW_LOG_SVC 事件定义已并入 HIVIEWDFX 域）**：`HIVIEWDFX / RELIABILITY / KERNEL_VENDOR / KERNEL_HMFS / CHR /
POWERTHERMAL / FRAMEWORK`

**不随包（35 域）**：AAFWK/ACE/APPSPAWN/AUDIO_DRV/BATTERY/BT_SERVICE/CAM_DRV/CAMERA_ARCH/
CAMERA_IPS/CJ_RUNTIME/COMM_RADAR/COMMUNICATION/DATA_MONITOR_SVC/DSOFTBUS/FINGERPRINT/
GRAPHIC_EFFECT/HMOS_SVC_BROKER/LCD/LOCATION/MIGRATESERVER/NEARLINK_SERVICE/PERFORMANCE/
PHONE/RUNTIME_PROFILER/SECURE_ELEMENT/SENSOR_DRV/SENSORHUB/THP/TOOLS_HMFS/TV_ACCESSORY/
UPDATE_DUE/VIBRATOR/WATCH_SENSORHUB/WEBVIEW/ACCESSORY

**共享模板（template/）**：随包域 import 引用的 DFX 通用模板（BBOX_LOGS/BBOX_HISTORY_LOGS/
TEE_LOG/FP_TEE_CRASH_LOG/HMFS_TOOLS_LOGS/STABILITY_FREEZE_LOG_BETA）。
CHR/POWERTHERMAL 域引用的手机硬件模板（MODEM_LOGS/CALL_FAULT/*_FOR_POWER_BETA 等）**不随包**：
这些域在 small 设备上不触发，import 缺失被 TarFileParser 静默跳过，不影响 DFX 主链。
产品侧如需采集对应域，可自行补充模板。

### 生成 fault.tar + fault.json

```bash
python3 config/gen_fault_log_pack_config.py config/fault [out_dir]
```

- 输入：`config/fault/loglist/<domain>/<eventName>.json`（模板，126 个）+ `config/fault/template/`（共享，6 个）
- 输出：`fault.tar` + `fault.json`（索引，key = `domain/eventName`，value = [block_pos, block_count]）；
  给 `out_dir` 时输出到该目录（根 BUILD.gn 的 `fault_log_pack_config_gen` action 即此用法），
  缺省输出在源目录旁
- 由 `TarFileParser`（`engineservice/log_service/src/tar_file_parser.cpp`）运行时解析，`LogFileManager::GetLogItems(FAULT,
  domain, eventName)` 按 `domain/eventName` 查索引读 tar 块。
- 安装：根 BUILD.gn `fault_log_pack_config` copy 安装到 `/system/etc/hiview/`
  （`LogFileManager::InitConfigPath` 的 `SYSTEM_ETC_DIR_NAME`），随 `hiview_small` 构建自动进镜像。

## 5. 目录/目录权限（init cfg）

故障打包目录由产品 init cfg（`vendor/hisilicon/hispark_taurus_linux/init_configs/init_linux_3516dv300_openharmony_{debug,release}.cfg` 的 init job）创建：

```
mkdir /data/log/logpack 0775 system log
mkdir /data/log/logpack/temp 0770 hiview system
mkdir /data/log/hiview/log_service 0770 hiview system
```

## 6. 验证清单

- [x] plugin_config（仓内 `service/config/plugin_config`）含 `FaultLogPackPlugin` 行，静态加载成功
- [x] listener_rule 文件存在（仓内 copy 直装），FAULT 事件能投递到 `OnEventListeningCallback`
- [x] `fault_log_pack_config_gen` action 生成 fault.tar/fault.json 成功（fault.json 索引 132 条）
- [ ] fault.json 中每个随包域模板可被 TarFileParser 解析
- [ ] 触发一个 FAULT 事件（如 HIVIEWDFX 域）→ 按配置采集 → 生成 zip + maintain_info → 打包记录入库
