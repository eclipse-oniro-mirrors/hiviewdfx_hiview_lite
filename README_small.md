# hiview_lite — small设备hisysevent服务端

## 概述

本仓 hiview_lite 在原有 mini 设备形态（`hiview_lite_static`，负责 DFX 子系统
DEVICE_INIT / CORE_INIT 初始化，见 README.md）基础上，新增 small 设备
hiview 服务端（daemon）形态，即 hievent_lite README_small 待办中
“事件服务端：hiview_lite/small（设计文档 4.5.2）”的落地，由 standard 仓
`base/hiviewdfx/hiview` 裁剪适配而来。

small 形态下本仓交付 `/bin/hiview` 常驻进程，承接 hievent_lite small 客户端
（libhisysevent 打点、libhisyseventmanager 订阅/查询）的事件接收、校验、
隐私管控、存储、订阅分发与查询服务，并保留 fault log 打包引擎
（hiview_engine/log_service）。

## 功能清单

- 事件接收：epoll 监听 init 预建的 `/dev/unix/socket/hisysevent`
- 事件校验：按 hisysevent.def 校验 (domain, name) 并补全 level/tag；
  日阈值/周流量管控、去重、上报间隔管控（event_validator）
- 隐私管控：UE 域事件开关、事件 privacy 配置过滤（privacy_controller）
- 订阅分发：按 listener_rule 将事件回调给订阅监听者（sys_dispatcher）
- 事件存储：按域目录平面 db 分类型分页落盘，序号持久化，FAULT 类型
  支持备份 zip 与上传目录迁移（base/event_store）
- 事件查询服务：samgr_lite `SysEventService` 提供订阅监听与查询
- 事件定义管理：hisysevent yaml → hisysevent.zip → daemon 启动解压 def
- fault log 打包：tar 打包、流量管控、老化清理（hiview_engine）

## 事件链路

```
打点：业务进程 HiSysEventWrite
  → /dev/unix/socket/hisysevent（SOCK_DGRAM）
  → EventServer（epoll）→ SysEventSource
  → SysEventPipeline：EventValidator → PrivacyController
                       → SysEventDispatcher → SysEventStore（落盘）

订阅/查询：业务进程 libhisyseventmanager（hievent_lite 仓）
  → samgr_lite → SysEventService
    （funcId：ADD_LISTENER=0 / REMOVE_LISTENER=1 / QUERY=2）
```

插件与 pipeline 由 `service/config/plugin_config` 声明式装配
（6 插件 + 1 pipeline）；`/system/etc/hiview/dispatch_rule/` 为空时事件
默认路由 SysEventPipeline。

## 目录结构

```
hiview_lite/
├── service/
│   ├── main.cpp                 # small daemon 入口（hiview_small_exe → /bin/hiview）
│   ├── config/                  # plugin_config、hiview.cfg（init 服务定义）
│   └── mini/                    # mini 设备实现（原有）
├── core/                        # 插件框架（平台初始化、插件加载、pipeline、事件循环）
├── base/                        # 基础库（hiviewbase）
│   ├── event_raw/               # 事件原始数据编码
│   ├── event_store/             # 事件存储（分页 db、备份、序号持久化）
│   ├── event_report/            # 事件上报（daemon 自身 HIVIEWDFX 域打点）
│   ├── logstore/                # 日志存储
│   ├── running_status_logger/   # 运行状态日志
│   ├── src/event_json_parser.cpp # def 解析（校验 + level/tag 补全）
│   └── utility/                 # 文件/zip/配置工具（含 def 解压加载）
├── adapter/
│   ├── service/                 # 系统参数等适配（param_wrapper_small）
│   └── plugins/eventservice/service/  # SysEventService（samgr_lite 服务端）
├── plugins/
│   ├── sysevent_source/         # 事件源（EventServer epoll + socket 设备）
│   ├── event_validator/         # 事件校验（def/阈值/去重）
│   ├── privacy_controller/      # 隐私管控
│   ├── sys_dispatcher/          # 订阅分发
│   ├── event_store/             # SysEventStore 落盘插件
│   └── hiview_engine/           # fault log 打包引擎（log_service/event_report）
├── hisysevent/                  # 事件定义 yaml（hisysevent.yaml + hiviewdfx.yaml）
├── build/                       # gen_hisysevent_def.py 等
├── utility/                     # 公共工具
├── BUILD.gn                     # hiview_lite（mini）+ hiview_small（small）
├── README.md / README_zh.md     # mini 说明
└── README_small.md              # 本文档
```

## 构建

- small 组件入口：`//base/hiviewdfx/hiview_lite:hiview_small`
  （`hiview_small_exe` + `hiview_hisysevent_def` + `hiview_runtime_configs` +
  `hiview_listener_rule` + `hiview_init_cfg` + `fault_log_pack_config`）
- mini 组件入口：`//base/hiviewdfx/hiview_lite:hiview_lite`（原有）

small 依赖部件：hilog_lite、samgr_lite、safwk_lite、ipc、utils_lite、
permission_lite、jsoncpp、cJSON、init、hievent_lite、
bounds_checking_function。

## 镜像交付物与启动

| 产物 | 说明 |
|---|---|
| `/bin/hiview` | daemon 主进程 |
| `/system/etc/hiview/plugin_config` | 插件/pipeline 声明（6 插件 + 1 pipeline） |
| `/system/etc/hiview/hiview_platform_config` | 平台配置（WORK_DIR=/data/log/hiview/） |
| `/system/etc/hiview/event_store_config.json` | 分事件类型存储参数（StoreDay/PageSize/MaxFileSize 等，文件大小单位 KB） |
| `/system/etc/hiview/hisysevent.zip` | 事件定义（yaml 生成，daemon 启动解压为 def） |
| `/system/etc/hiview/listener_rule/FaultLogPackPlugin` | 订阅规则（FAULT 类型） |
| `/system/etc/hiview/fault.json + fault.tar` | fault log 打包配置（gen_fault_log_pack_config.py 生成） |
| `/system/etc/init/hiview.cfg` | init(lite) 服务：init job `start hiview`，uid hiview，预建 hisysevent socket（SOCK_DGRAM 0660），once=0（退出由 init 自动拉起） |

进程启动序列（`service/main.cpp`）：
`InitSysEventService()`（注册 samgr_lite SysEventService）→
`SAMGR_Bootstrap()` → `HiviewPlatform::InitEnvironment()`（解析配置、
加载插件、`StartEventSource` 解压并加载 def）→ `StartLoop()`。

## 适配要点

1. **插件静态化**：standard 的插件动态加载（.so）裁剪，改为 plugin_config
   声明 + `REGISTER` 宏静态注册；插件/管道/线程绑定声明式配置。
2. **samgr_lite 服务端**：SysEventService 以 `IServerProxy::Invoke` +
   `IpcIo` 重写（服务名 `SysEventService`，funcId 3 个，与 hievent_lite
   small 客户端代理对齐）；查询规则数上限 100，查询结果经回调 IpcIo 返回。
3. **打点链路不变**：事件仍经 `/dev/unix/socket/hisysevent` UNIX socket
   上报，EventServer 以 epoll 多路复用接收（与 standard 同源路径）。
4. **def 加载链**：`hisysevent/*.yaml` → `gen_hisysevent_def.py` →
   `hisysevent.zip` → daemon 启动解压至
   `/data/service/el1/public/hiview/unzip_configs/sys_event_def/hisysevent.def`
   （`hiview_config_version` 版本文件控制本地/云端更新优先级）；事件校验与
   level/tag 补全依赖该 def。
5. **事件存储 lite 化**：按域目录平面 db，文件名
   `NAME-类型ID-级别-序号-文件号.db`（类型 ID：FAULT=1 STATISTIC=2
   SECURITY=3 BEHAVIOR=4，级别来自 def 补全）；`event_sequence` 序号持久化；
   FAULT 类型可备份为 zip 并迁移至上传目录。
6. **参数适配**：system parameter 经 `adapter/service` 的
   param_wrapper_small 适配（init 系统参数服务）。
7. **fault log 打包引擎保留**：log_service 提供 tar 打包、流量管控
   （storage_threshold.json）、老化清理与备份；打包配置 fault.json/fault.tar
   随包交付，随包开源域 7 个（HIVIEWDFX/RELIABILITY/KERNEL_VENDOR/
   KERNEL_HMFS/CHR/POWERTHERMAL/FRAMEWORK，原 HIVIEW_LOG_SVC 域事件定义
   已并入 HIVIEWDFX 域）。

## 运行时数据布局

| 路径 | 内容 |
|---|---|
| `/data/log/hiview/` | daemon 工作目录（hiview_platform_config WORK_DIR） |
| `/data/log/hiview/sys_event_db/<DOMAIN>/` | 事件库（平面 db 分页文件） |
| `/data/log/hiview/sys_event_db/event_sequence` | 全局事件序号（含 backup） |
| `/data/log/hiview/tc_db/` | 流量管控数据库（log_service） |
| `/data/log/logpack/faultlog/` | fault log 打包产物（含 hiviewdfx 子目录） |
| `/data/service/el1/public/hiview/unzip_configs/sys_event_def/` | 解压后的事件定义 def |

## 能力对比：small vs standard

对比对象：small（本仓 `hiview_small` 部件）vs standard（
`base/hiviewdfx/hiview` 仓）。

| 能力维度 | standard | small（裁剪后） |
|---|---|---|
| 事件接收（UNIX socket） | ✅ | ✅ 同源（/dev/unix/socket/hisysevent） |
| def 校验/level·tag 补全 | ✅ | ✅ 同源保留 |
| 阈值/去重/上报间隔 | ✅ | ✅ lite 版保留 |
| 事件存储 | ✅ SysEventDb | ✅ 按域平面分页 db |
| 订阅监听（NATIVE） | ✅ Binder（IDL） | ✅ samgr_lite + IpcIo 回调 |
| 查询（NATIVE） | ✅ Binder（IDL） | ✅ samgr_lite + IpcIo |
| 导出（Export） | ✅ | ❌ 裁剪（与 hievent_lite 客户端侧一致） |
| 事件订阅器（Subscribe） | ✅ | ❌ 裁剪（funcId 仅 3 个） |
| 插件动态加载（.so） | ✅ | ❌ 静态编译 + 声明式装配 |
| fault log 打包引擎 | ✅ | ✅ 保留（log_service/流量管控/老化） |
| beta 配置/云端配置下发 | ✅ | ❌ 裁剪（无云端，仅随包） |
| 命令行查询 | ✅ | ✅ hisysevent 工具（hievent_lite 仓提供） |

### 依赖对比

| 依赖 | standard | small（裁剪后） |
|---|---|---|
| IPC | ipc（完整 Binder）、samgr | ipc（ipc_lite）、samgr_lite |
| 权限 | access_token | permission_lite |
| 工具库 | c_utils、jsoncpp、hilog | utils_lite、jsoncpp、cJSON、bounds_checking、hilog_lite |
| 参数 | 系统参数完整服务 | init 系统参数（param_wrapper_small 适配） |
| 客户端仓 | base/hiviewdfx/hisysevent | hievent_lite（libhisysevent/libhisyseventmanager） |

## 与 hievent_lite（small 客户端）的对应关系

| 客户端（hievent_lite 仓） | 服务端（本仓） |
|---|---|
| libhisysevent 打点（HiSysEvent_Write，UNIX socket） | EventServer/SysEventSource → SysEventPipeline |
| libhisyseventmanager AddListener/RemoveListener | SysEventService funcId 0/1 + sys_dispatcher 回调 |
| libhisyseventmanager Query | SysEventService funcId 2（查询 event_store） |
| JSI write（可选开关） | 同打点链路 |

## 待办

- dispatch_rule 当前为空目录（事件默认路由 SysEventPipeline），如需按
  域/事件精细分流可补充规则文件
- JS 侧订阅/查询能力如需，客户端（hievent_lite JSI）与服务端
  （SysEventService funcId 0/2）可按 write 同构迭代
