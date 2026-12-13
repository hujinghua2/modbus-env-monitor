# Modbus Env Monitor

基于 Qt6 + QML 的工业物联网 Modbus TCP 环境监控上位机，通过 Modbus 协议实时采集下位机（ESP32）传感器数据，支持可视化、远程控制与历史存储。

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![C++](https://img.shields.io/badge/C%2B%2B-17-00599C.svg)
![Qt](https://img.shields.io/badge/Qt-6.8-41CD52.svg)
![UI](https://img.shields.io/badge/UI-QML-41CD52.svg)

## 功能特性

- **6 路传感器实时采集**：温度、湿度、光照、土壤湿度、气体、雨滴，每路独立采集间隔
- **折线图可视化**：3 分钟滑动窗口，光照数据归一化同轴显示
- **光照远程控制**：写寄存器走 VIP 队列，优先于读取响应
- **SQLite 历史存储**：批量缓冲写入，30 天自动清理
- **断线自动重连**：指数退避（2s → 30s）+ 致命 errno 检测 + 看门狗
- **配置热重载**：文件监控 + 界面触发，改动即时生效

## 界面预览

### 主界面

![主界面](image/1.png)

### 配置界面

![配置界面](image/2.png)

### 下位机信息界面

![下位机信息界面](image/3.jpg)

### 下位机传感器数据界面

![下位机传感器数据界面](image/4.jpg)

## 快速开始

### 环境要求

- Qt 6.8.3（MSVC 2022 64 位），安装时勾选 **Quick、Sql、Charts、Widgets** 模块
- CMake 3.x
- libmodbus 已内置（`src/3rdparty/libmodbus`），无需单独安装

### 构建

```sh
# 1. 把 CMAKE_PREFIX_PATH 改成你的 Qt 安装路径
cmake -B build -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH=你的Qt路径
# 2. 编译
cmake --build build
# 3. 运行（默认读 config.json）
./appQt_Modbus_Project.exe
```

### 连接下位机

```sh
./appQt_Modbus_Project.exe --ip 192.168.1.100 --port 502
```

首次运行会在 `%LOCALAPPDATA%/AquaSys/ModbusMonitor/` 生成 `config.json`，可直接编辑，保存后自动热重载。

## 软件架构

```
┌─────────────────────────────────────────────────────────────┐
│                      Main Thread (主线程)                      │
│  ┌──────────────┐  ┌──────────────────┐  ┌───────────────┐  │
│  │  Main.qml    │  │   AppManager     │  │  QML Pages    │  │
│  │  侧边栏导航   │◄─┤   中台调度器      ├──►  HomePage     │  │
│  │  连接状态指示 │  │   信号分发/控制    │  │  ConfigPage   │  │
│  └──────────────┘  └──────┬───────────┘  │  VideoPage    │  │
│                           │              └───────────────┘  │
├───────────────────────────┼─────────────────────────────────┤
│                Worker Thread 1 (Modbus 子线程)               │
│  ┌────────────────────────▼────────────────────────────────┐│
│  │              ModbusTcpClient                             ││
│  │  libmodbus 封装: connect / read_registers / write_register││
│  │  致命 errno 检测 / 连续失败计数器 / 被动断连感知          ││
│  └─────────────────────────────────────────────────────────┘│
├─────────────────────────────────────────────────────────────┤
│                Worker Thread 2 (SQL 子线程)                   │
│  ┌─────────────────────────────────────────────────────────┐│
│  │              DatabaseManager                             ││
│  │  批量缓冲 INSERT (50条) / 5s 定时刷盘 / 30天自动清理     ││
│  └─────────────────────────────────────────────────────────┘│
└─────────────────────────────────────────────────────────────┘
```

## 设计模式

- **策略模式（多态）**：`SensorHandler` 抽象基类 + 6 个具体子类，`keyword()` 匹配 + `update()` 分发，新增传感器只需新增子类并注册
- **指数退避重连**：初始 2s，每次失败翻倍，上限 30s。致命 errno（ECONNRESET 等）直接判死，ETIMEDOUT 累计 3 次判死
- **看门狗**：30 秒无数据主动踢断 → 走重连链路
- **时间轮询调度器**：每个传感器有独立 `intervalMs`，`m_busyAddresses` 防重复读取，写队列 VIP 优先
- **文件热重载**：`QFileSystemWatcher` 监控 config.json，变化自动重载配置 + 重连
- **界面热重载**：ConfigPage 可输入新 IP/端口，C++ `reconnectWithParams()` 覆盖配置并重连

## 使用说明

### 命令行参数

```sh
./appQt_Modbus_Project.exe --ip 192.168.1.100 --port 502   # 指定目标设备
./appQt_Modbus_Project.exe -h                                # 查看帮助
```

### 界面操作

- 左侧滑块控制光强（松开瞬间下发指令）
- 右侧折线图 3 分钟滑动窗口，光照数据归一化到 0-100 轴
- 系统设置页可修改 IP/端口 → 点击"重新连接"热重载
- 侧边栏底部绿点/红点指示连接状态

### 修改配置文件

- 手动编辑 `config.json`（路径在日志中打印）→ 保存 → 自动热重载
- 各传感器可独立配置采集间隔、缩放因子、寄存器类型

### ESP32 硬件

- 烧录 `sketch_jun6a.ino`
- 6 路模拟传感器（地址 0-5）+ 1 路光强控制（地址 10）
- 支持重连（hasClient/available 模式），断线自动恢复

## 许可证

本项目采用 [MIT 许可证](LICENSE)。

`src/3rdparty/libmodbus` 为第三方库（LGPL-2.1-or-later），版权归 Stéphane Raimbault，详见 [libmodbus/NOTICE](src/3rdparty/libmodbus/NOTICE)。

## 参与贡献

1. Fork 本仓库
2. 新建 Feat_xxx 分支
3. 提交代码
4. 新建 Pull Request
