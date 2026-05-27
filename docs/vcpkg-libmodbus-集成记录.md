# Qt6 + CMake 项目集成 C/C++ 第三方库完整指南

> 以 libmodbus 为例，记录从 vcpkg 预编译库到本地源码二次开发的完整过程。

## 两种集成方式

| 方式 | 适用场景 | 通俗理解 |
|------|----------|----------|
| vcpkg `find_package` | 只用不改，拿来即用 | 去商店买成品，包装盒不拆 |
| `add_subdirectory` 本地源码 | 需要改源码，二次开发 | 把原料买回家，自己加工 |

---

## 方式一：vcpkg 预编译库（快速集成）

### 1. 搜索

```bash
vcpkg search modbus
```

结果：`libmodbus`（C 库）、`qtserialbus`（Qt6 官方）、`qt5-serialbus`（Qt5）。

### 2. 安装

```bash
vcpkg install libmodbus
```

文件安装到 `vcpkg/installed/x64-windows/`：

```
installed/x64-windows/
├── include/modbus/           # 头文件（编译时用）
│   ├── modbus.h
│   ├── modbus-rtu.h
│   ├── modbus-tcp.h
│   └── modbus-version.h
├── lib/
│   └── modbus.lib            # 导入库（链接时用）
├── bin/
│   └── modbus.dll            # 动态库（运行时用）
└── share/libmodbus/
    └── libmodbusConfig.cmake  # CMake 查找配置文件
```

三种文件关系：
- `.h` → 编译器读，知道函数长什么样
- `.lib` → 链接器读，知道函数在 .dll 里的地址
- `.dll` → 运行时加载，真正执行代码

### 3. CMakeLists.txt 写法

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyProject VERSION 0.1 LANGUAGES C CXX)  # 注意：C 和 CXX 都要

# 指明 vcpkg 安装位置（替代 -DCMAKE_TOOLCHAIN_FILE）
set(CMAKE_PREFIX_PATH "E:/bin/vcpkg/vcpkg/installed/x64-windows")

find_package(Qt6 REQUIRED COMPONENTS Quick)
find_package(libmodbus CONFIG REQUIRED)    # 自动找到头文件和库

add_subdirectory(src/3rdparty/libmodbus)

# ... 中间省略 target、qml 等配置 ...

target_link_libraries(MyApp
    PRIVATE Qt6::Quick
    PRIVATE modbus    # 注意：目标名是 modbus，不是 libmodbus
)
```

### 4. 使用

```cpp
#include <modbus/modbus.h>    // 路径来自 vcpkg/installed/x64-windows/include/

modbus_t *ctx = modbus_new_tcp("192.168.1.100", 502);
modbus_connect(ctx);
```

### 5. 常见坑

- `CMAKE_TOOLCHAIN_FILE` 在 CMakeLists.txt 里 set 无效，必须命令行传或用 `CMAKE_PREFIX_PATH` 替代
- 注意链接目标名是 `modbus` 不是 `libmodbus`
- `project()` 里如果引用了 C 写的库，`LANGUAGES` 必须包含 `C`
- vcpkg 默认装动态库（DLL），运行时 dll 要在 exe 旁边或 PATH 里
- 想静态链接用 `vcpkg install libmodbus:x64-windows-static`

---

## 方式二：本地源码（可二次开发）

当你需要修改库源码时，把它直接放到项目里。

### 1. 获取源码

```bash
git clone https://github.com/stephane/libmodbus.git src/3rdparty/libmodbus
```

### 2. 精简文件

git clone 拉下来的是整个仓库（文档、测试、autotools 构建脚本），只保留核心：

```
保留：所有 .c 和 .h 文件
删除：AUTHORS, README, docs/, tests/, m4/, configure.ac, Makefile.am 等
```

精简后目录（13 个文件）：

```
src/3rdparty/libmodbus/
├── CMakeLists.txt
├── config.h              # 平台兼容配置（自己写）
├── modbus-version.h       # 版本号（自己写）
├── modbus.h
├── modbus.c
├── modbus-data.c
├── modbus-private.h
├── modbus-rtu.h
├── modbus-rtu.c
├── modbus-rtu-private.h
├── modbus-tcp.h
├── modbus-tcp.c
└── modbus-tcp-private.h
```

### 3. 手动补两个文件

原始仓库通过 autotools（`./configure`）自动生成 `config.h` 和 `modbus-version.h`，Windows 上跑不了 autotools，必须手动写。

**config.h** — 平台兼容层。`modbus.c` 第一行就是 `#include <config.h>`，它告诉代码当前平台有哪些 API 可用：

```c
// Windows 有的
#define HAVE_WINSOCK2_H 1     // Socket 网络通信
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1

// Windows 没有的（Linux 专用）
/* #undef HAVE_TERMIOS_H */   // Linux 串口控制
/* #undef HAVE_NETINET_IN_H */
/* #undef HAVE_ARPA_INET_H */
/* #undef HAVE_SYS_IOCTL_H */
```

一份 Windows 版本的 config.h 可以直接从其他项目复制过来用。

**modbus-version.h** — 版本号宏，`modbus.h` 里 include 了它：

```c
#ifndef MODBUS_VERSION_H
#define MODBUS_VERSION_H

#define LIBMODBUS_VERSION_MAJOR (3)
#define LIBMODBUS_VERSION_MINOR (1)
#define LIBMODBUS_VERSION_MICRO (12)
#define LIBMODBUS_VERSION 3.1.12
#define LIBMODBUS_VERSION_STRING "3.1.12"
#define LIBMODBUS_VERSION_HEX \
    ((LIBMODBUS_VERSION_MAJOR << 16) | (LIBMODBUS_VERSION_MINOR << 8) | (LIBMODBUS_VERSION_MICRO << 0))
#define LIBMODBUS_VERSION_CHECK(major, minor, micro) \
    (LIBMODBUS_VERSION_MAJOR > (major) || \
     (LIBMODBUS_VERSION_MAJOR == (major) && LIBMODBUS_VERSION_MINOR > (minor)) || \
     (LIBMODBUS_VERSION_MAJOR == (major) && LIBMODBUS_VERSION_MINOR == (minor) && \
      LIBMODBUS_VERSION_MICRO >= (micro)))

#endif
```

### 4. 给 libmodbus 写 CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.16)

project(modbus LANGUAGES C)     # libmodbus 是 C 写的

# 列出所有文件（.h 也要列，让 IDE 能显示）
set(MODBUS_SOURCES
    modbus.c
    modbus-rtu.c
    modbus-tcp.c
    modbus-data.c

    modbus.h
    modbus-private.h
    modbus-rtu.h
    modbus-rtu-private.h
    modbus-tcp.h
    modbus-tcp-private.h
    modbus-version.h
    config.h
)

add_library(modbus SHARED ${MODBUS_SOURCES})

target_include_directories(modbus PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(WIN32)
    target_compile_definitions(modbus PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_link_libraries(modbus PRIVATE ws2_32)
else()
    target_link_libraries(modbus PRIVATE m pthread)
endif()
```

### 5. 主 CMakeLists.txt 写法

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyProject VERSION 0.1 LANGUAGES C CXX)    # C 和 C++ 都要

find_package(Qt6 REQUIRED COMPONENTS Quick)

add_subdirectory(src/3rdparty/libmodbus)    # 把子目录的代码纳入编译

# ... target、qml 等配置 ...

target_link_libraries(MyApp
    PRIVATE Qt6::Quick
    PRIVATE modbus
)
```

### 6. 使用（include 路径不同了）

```cpp
// 源码在项目里，头文件路径就是 src/3rdparty/libmodbus/
// CMakeLists.txt 里 target_include_directories 设了 PUBLIC，外部自动获得路径
#include <modbus.h>    // 不是 <modbus/modbus.h> 了
```

---

## 两种方式对比总结

| | vcpkg find_package | add_subdirectory 本地源码 |
|---|---|---|
| 源码可见 | 不可见，在 vcpkg 安装目录 | 在项目 src/3rdparty/ 下，随时看 |
| 能否修改 | 不能（除非去 vcpkg 目录改） | 可以，改完编译即生效 |
| 项目结构 | 干净，只有 CMakeLists.txt 几行配置 | 多了一个子目录，十几个文件 |
| 换机器 | 需要装 vcpkg 并 install | 源码跟着走，无需额外安装 |
| 适用场景 | 稳定依赖，不改源码 | 需要二次开发、调试、学习 |

---

## 踩坑清单

1. **`CMake can not determine linker language for target: modbus`** → `project()` 里只写了 `CXX`，需要用 C 库时必须加 `C`：`LANGUAGES C CXX`

2. **`Could not find a package configuration file provided by "libmodbus"`** → CMake 找不到 vcpkg 的安装路径，用 `CMAKE_PREFIX_PATH` 或传 toolchain 文件

3. **Qt Creator 项目树看不到 .h 文件** → .h 文件虽然不编译，但要列在 `add_library/add_executable` 里，Qt Creator 才会显示

4. **`CMAKE_TOOLCHAIN_FILE` set 在 CMakeLists.txt 里无效** → 这个变量必须在 cmake 命令行通过 `-D` 传递

5. **git clone 拉下来一堆多余文件** → autotools 仓库自带文档/测试/构建脚本，集成到项目时只保留 .c 和 .h
