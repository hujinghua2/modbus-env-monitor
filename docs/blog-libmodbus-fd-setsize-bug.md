# 记一次 libmodbus "Invalid argument" 错误的排查与修复

> 一个跨平台 API 设计差异引发的经典 bug，在 Windows 上浪费了我一整个晚上。

---

## 1. 背景

最近在用 Qt 6 + libmodbus 做一个 Modbus TCP 客户端，用于监控温室环境数据（温度、湿度、光照、土壤湿度等）。项目结构很简单：

```
AppManager  →  ModbusTcpClient  →  libmodbus（C 库）
   ↑                ↑
  QML 界面      封装的 C++ 类
```

在 `AppManager::init()` 里，我写死了连接本地的 Modbus 模拟器：

```cpp
// appmanager.cpp
m_modbus->connectDevice("127.0.0.1", 5020);
```

`ModbusTcpClient::connectDevice()` 的代码也很常规——创建 modbus 上下文、设置超时、发起连接：

```cpp
mb = modbus_new_tcp(ip.toUtf8().constData(), port);
modbus_set_response_timeout(mb, 3, 0);
modbus_connect(mb);
```

这看起来没有任何问题。编译通过，程序启动，然后——

---

## 2. 症状

程序启动后，日志输出如下：

```
2026-05-29 20:49:48.336 [DEBUG] 日志系统已经成功启动!
2026-05-29 20:49:48.344 [INFO ] 连接本地 127.0.0.1:5020 ...
2026-05-29 20:49:48.347 [INFO ] "正在尝试连接 Modbus 设备 [127.0.0.1:5020]..."
2026-05-29 20:49:48.361 [ERROR] "Modbus 连接失败: Invalid argument"
2026-05-29 20:49:48.363 [ERROR] 通讯兵遭遇错误 -> "Modbus 连接失败: Invalid argument"
```

关键线索：

- **时间间隔只有 14ms**：从 `正在尝试连接` 到 `连接失败`，中间仅仅 14 毫秒。
- **错误信息是 "Invalid argument"（EINVAL）**：不是 "Connection refused"（ECONNREFUSED），不是 "Connection timed out"（ETIMEDOUT），而是参数无效。
- **IP 地址和端口都正确**：`127.0.0.1:5020`，没有拼写错误。

如果对端没有服务器在监听，正常的错误应该是 **"Connection refused"**；如果网络不通，应该是超时。但 **"Invalid argument"** 意味着 TCP 连接根本没发出去，在本地就被某个校验逻辑拦截了。

---

## 3. 排查过程

### 3.1 第一反应：Qt 临时对象生命周期问题？

看到这行代码，第一反应是经典的 Qt 坑：

```cpp
mb = modbus_new_tcp(ip.toUtf8().constData(), port);
```

`ip.toUtf8()` 返回一个**临时的 `QByteArray`**，`.constData()` 返回指向其内部缓冲区的 `const char*`。如果 `modbus_new_tcp()` 没有**立即拷贝**这个字符串，而是存储了指针，那么当临时对象在分号结束后销毁时，指针就变成了野指针。

检查 libmodbus 源码 `modbus.c` 第 970 行：

```c
modbus_t *modbus_new_tcp(const char *ip, int port)
{
    // ...
    if (ip != NULL) {
        dest_size = sizeof(char) * 16;
        ret_size = strlcpy(ctx_tcp->ip, ip, dest_size);  // ← 立即拷贝到内部缓冲区
        // ...
    }
    ctx_tcp->port = port;
    // ...
}
```

`strlcpy` 在函数返回前就把字符串拷贝到了 `ctx_tcp->ip[16]` 中。临时对象销毁时，拷贝已经完成。**这个方向排除。**

### 3.2 第二反应：Windows Socket 初始化问题？

libmodbus 在 Windows 上需要 `WSAStartup()` 初始化 Winsock。虽然 Qt 的 `QCoreApplication` 内部会调用它，但 libmodbus 自己也会再调一次（`modbus-tcp.c` 第 71 行）：

```c
static int _modbus_tcp_init_win32(void)
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        errno = EIO;
        return -1;
    }
    return 0;
}
```

如果这个函数失败，`errno` 会被设为 `EIO`（Input/output error），而不是 `EINVAL`（Invalid argument）。**这个方向也排除。**

### 3.3 第三反应：`inet_pton` 解析 IP 失败？

在 `_modbus_tcp_connect()` 中，IP 字符串通过 `inet_pton()` 转换为二进制：

```c
rc = inet_pton(addr.sin_family, ctx_tcp->ip, &(addr.sin_addr));
if (rc <= 0) {
    close(ctx->s);
    ctx->s = -1;
    return -1;  // ← 注意：这里没有显式设置 errno！
}
```

如果 `inet_pton` 返回 0（表示字符串格式无效），它**不会设置 `errno`**（在 Windows 上尤其如此）。所以 `errno` 会保留之前的值——但之前的值应该是 0 或其它正常值，不太可能是 EINVAL。

而且 `"127.0.0.1"` 无论如何也是合法的 IPv4 地址。**这个方向也排除。**

### 3.4 关键突破：追踪 EINVAL 的来源

在 `modbus-tcp.c` 中全局搜索 `EINVAL`，发现有两个地方显式设置了它：

**位置一 —— `_modbus_tcp_connect()` 第 365-376 行：**

```c
ctx->s = socket(PF_INET, flags, 0);   // socket 创建成功
if (ctx->s < 0) {
    return -1;
}

if (ctx->s >= FD_SETSIZE) {           // ← 就是这一行！
    if (ctx->debug) {
        fprintf(stderr,
                "ERROR Socket descriptor %d exceeds FD_SETSIZE (%d)\n",
                ctx->s, FD_SETSIZE);
    }
    close(ctx->s);
    ctx->s = -1;
    errno = EINVAL;                   // ← 设置 EINVAL
    return -1;
}
```

**位置二 —— `_connect()` 第 308-311 行：**

```c
FD_ZERO(&wset);
if (sockfd >= FD_SETSIZE) {           // ← 同样的问题
    errno = EINVAL;
    return -1;
}
```

**问题聚焦到 `FD_SETSIZE`。** 它在 Windows 上的默认值是多少？答案是 **64**。

那么 Windows 上 `socket()` 返回的句柄值通常是多少？在现代 Windows 10 上，`socket()` 返回的句柄值通常在 **几百**（比如 0x160 = 352）。

**352 >= 64 → 命中检查 → errno = EINVAL → "Invalid argument"！**

TCP 连接根本没机会发起，在 socket 创建成功后的下一刻就被这个检查拦了下来。这也解释了为什么时间间隔只有 14ms。

---

## 4. 根因分析：`fd_set` 在 Unix 和 Windows 上的实现差异

### 4.1 为什么会有这个检查？

要理解这个 bug，必须先理解 `fd_set` 和 `select()` 的历史。

在 **Unix/Linux** 上，`fd_set` 是一个**位图（bitmask）**：

```c
// Unix 上的 fd_set（简化版）
typedef struct {
    long fds_bits[FD_SETSIZE / (8 * sizeof(long))];  // 位图
} fd_set;
```

每个 bit 代表一个文件描述符的状态。文件描述符的值**直接作为位索引**：

```
fd_set 位图:
  bit 0: [0]  ← fd=0 的状态
  bit 1: [0]  ← fd=1 的状态
  bit 2: [1]  ← fd=2 正在被监视
  ...
  bit 63:[0]  ← fd=63 的状态
```

因此，**如果要监视 fd=352，就需要位图至少有 353 个 bit**。如果 `FD_SETSIZE=64`，fd=352 就越界了。这个检查 `fd >= FD_SETSIZE` 是**有必要的**——防止数组越界写入。

在 **Windows** 上，`fd_set` 是一个**数组**（在 `<winsock2.h>` 中定义）：

```c
// Windows 上的 fd_set（简化版）
typedef struct fd_set {
    u_int    fd_count;                        // 当前集合中的 socket 数量
    SOCKET   fd_array[FD_SETSIZE];            // socket 数组（默认 64 个槽位）
} fd_set;

#define FD_SET(fd, set) do {                  \
    if ((set)->fd_count < FD_SETSIZE)         \
        (set)->fd_array[(set)->fd_count++] = (fd);  \  // 追加到数组末尾
} while(0)
```

socket 句柄的值**与数组索引无关**——它只是被追加到数组的下一个空位：

```
Windows fd_set 数组:
  fd_array[0] = 352   ← socket 的值是 352，但存在数组的第 0 位
  fd_array[1] = 500   ← socket 的值是 500，但存在数组的第 1 位
  fd_array[2] = ...
  ...
  fd_array[63] = ...  ← 最多存 64 个 socket
  fd_count = 2        ← 当前有 2 个 socket 在集合中
```

### 4.2 核心矛盾

用一个类比来总结：

| | Unix/Linux | Windows |
|---|---|---|
| `fd_set` 实现 | **电影院座位表**——你的座位号就是你的身份 | **排队买票**——不管你编号多大，来了就排到队尾 |
| socket 值的含义 | 位置索引（必须 < 总座位数） | 身份标识（跟排队位置无关） |
| `FD_SETSIZE` 的含义 | 座位总数（也是最大 socket 值） | 最大排队人数（与 socket 值无关） |
| 检查 `fd >= FD_SETSIZE` | ✅ 有必要 | ❌ 完全错误 |

**libmodbus 的代码是为 Unix 语义编写的，但没有为 Windows 做适配。** 这就是 bug 的本质。

### 4.3 为什么 Qt 不受影响？

Qt 的 `QAbstractSocket` 在 Windows 上不使用 `select()` + `fd_set`，而是使用 `WSAAsyncSelect` 或 `WSAEventSelect` 配合 Qt 的事件循环。所以 Qt 完全绕过了这个问题。

libmodbus 作为一个纯 C 库，选择了 `select()` 作为跨平台的 I/O 多路复用方案，但没有处理好 Windows 上 `fd_set` 的语义差异。

---

## 5. 修复

### 方案一：源码修补——用 `#ifndef OS_WIN32` 跳过检查（已采用）⭐

**核心思路**：`modbus-tcp.c` 文件开头已经定义了一个平台宏：

```c
// modbus-tcp.c 第 9 行
#if defined(_WIN32)
# define OS_WIN32    // Windows 上自动定义
#endif
```

利用这个已有的宏，在所有错误的 `FD_SETSIZE` 检查外加一层条件编译，让它们在 Windows 上直接消失：

```c
// 修改前（Unix 和 Windows 都会执行）
if (ctx->s >= FD_SETSIZE) {
    errno = EINVAL;
    return -1;
}

// 修改后（Windows 上直接跳过，Unix 保持不变）
#ifndef OS_WIN32
if (ctx->s >= FD_SETSIZE) {
    errno = EINVAL;
    return -1;
}
#endif
```

**需要修补的 4 个位置**（都在 `src/3rdparty/libmodbus/modbus-tcp.c` 中）：

| 函数 | 行号（约） | 触发场景 |
|---|---|---|
| `_modbus_tcp_connect()` | ~365 | 发起 TCP 连接 |
| `_connect()` | ~308 | 底层 socket connect |
| `_modbus_tcp_flush()` | ~546 | 刷新缓冲区 |
| `_modbus_tcp_select()` | ~887 | 等待/接收数据 |

为什么是这 4 个？—— 它们覆盖了一条完整的 Modbus 客户端生命周期：**建立连接 → 发送请求 → 接收响应 → 异常恢复**。只要漏掉任何一个，程序总会在某个看似随机的地方再次崩掉 "Invalid argument"。

另外 3 处 `FD_SETSIZE` 检查（`modbus_tcp_accept`、`_modbus_tcp_pi_connect`、`_modbus_tcp_pi_accept`）位于服务器模式或 PI 后端中，客户端不使用，无需修改。

**优点**：
- 从语义层面消除了 bug，Windows 上不再用 Unix 规则判断 socket 合法性
- 不改动 CMakeLists.txt，不会引发构建缓存问题
- Unix 平台的逻辑完全不受影响

**缺点**：升级 libmodbus 版本时需要重新 patch。

---

### ⚠️ 踩坑记录：为什么不能改 CMakeLists.txt？

最初我尝试了另一种方案——在 CMakeLists.txt 中把 `FD_SETSIZE` 改大：

```cmake
target_compile_definitions(modbus PRIVATE FD_SETSIZE=65536)
```

这个做法在**理论上**可行（让 352 ≥ 65536 永远不成立），但**实践中引发了一连串诡异的问题**：

1. `FD_SETSIZE` 改了 → `<winsock2.h>` 中 `fd_set` 结构体大小变了
2. 结构体大小变了 → libmodbus 的 ABI 发生了变化
3. ABI 变了 → 编译出的 `modbus.dll` 与之前链接的导入库不匹配
4. 更致命的是，CMake 缓存记住了这个变化。即使把 CMakeLists.txt 还原，只要 build 目录没删干净，**链接就会持续失败**，报 `LNK2019: 无法解析的外部符号 __imp_modbus_new_tcp`

**教训**：修第三方库的跨平台 bug 时，改源码（`.c`/`.h`）比改构建系统（`CMakeLists.txt`）安全得多。构建系统改动容易污染 CMake 缓存，排查起来极其耗时。

---

### 方案二：使用 `modbus_new_tcp_pi()`（备选）

libmodbus 还提供了 PI（Protocol Independent）版本的 TCP 后端：

```cpp
mb = modbus_new_tcp_pi("127.0.0.1", "5020");
```

PI 后端使用 `getaddrinfo()` 而非 `inet_pton()`，理论上也能绕开部分问题。但本项目的 `config.h` 中 `HAVE_GETADDRINFO` 未定义，需要额外的编译配置，不推荐作为首选。

---

## 6. 总结与教训

### 6.1 这个 bug 为什么隐蔽？

1. **错误信息具有误导性**："Invalid argument" 让人第一反应是参数传错了，而非 socket 内部检查失败。
2. **跨平台差异隐藏在 C 标准库层面**：`fd_set` 的实现在 `sys/select.h`（Unix）和 `winsock2.h`（Windows）中完全不同，但很少有人会去读这两个头文件。
3. **代码路径上的"隐性假设"**：libmodbus 的开发者默认了 Unix 的 `fd_set` 语义，而这个假设在 Windows 上不成立。
4. **时间特征太短**：14ms 的失败时间排除了网络超时，指向本地校验失败，但没有直接提示是哪个校验。

### 6.2 排查这类问题的通用思路

1. **看时间特征**：毫秒级失败 → 不是网络问题 → 检查本地校验逻辑。
2. **追踪 errno 的设置点**：在源码中搜索 `errno = EINVAL`，反向追溯触发条件。
3. **理解 API 的平台差异**：当 C 库的行为在 Windows 和 Linux 上不一致时，去 MSDN 和 man pages 对比数据结构定义。
4. **不要信任跨平台 C 库在 Windows 上的表现**：即使是 libmodbus 这样成熟的库，也可能在 Windows 路径上藏着长期未被发现的 bug。

### 6.3 最后的反思

这个 bug 本质上是一个**类型系统错误**——在 Unix 上，socket 描述符的值和 `fd_set` 的容量之间的关系是**有意义的**；在 Windows 上，同一个检查变成了比较两个**语义不相关**的量（socket 标识符 vs 数组长度）。

跨平台代码中最危险的东西，不是语法错误或者逻辑错误，而是**在另一个平台上不成立的隐性假设**。

---

*2026 年 5 月 29 日，于排查 libmodbus 连接失败问题的深夜。*
