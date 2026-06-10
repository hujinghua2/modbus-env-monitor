# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build


### Build commands

```sh
# Configure (from project root)
cmake -B build -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH=your Qt prefix

# Build
cmake --build build
```

Qt 6.8.3 MSVC2022 at `your Qt prefix`. Requires Qt modules: Quick, Core, Sql, Charts, Widgets. QtCharts needs Widgets for QGraphicsView — failure to link Widgets causes QML "Unknown component" errors because the charts plugin silently fails to load. Full CMake regenerate required after adding new QML imports.

### Run

```sh
# Default (uses config.json)
./build/Desktop_Qt_6_8_3_MSVC2022_64bit-Debug/Qt_Modbus_Project/appQt_Modbus_Project.exe

# With command-line overrides
./appQt_Modbus_Project.exe --ip 192.168.1.100 --port 502
```

Config auto-generated at `%LOCALAPPDATA%/AquaSys/ModbusMonitor/config.json` on first run. Database at same path as `history.db`.

### Hardware simulation

ESP32 Modbus TCP Server: `sketch_jun6a.ino`. Arduino IDE, U8g2 SSD1306 128×64 I2C OLED on pins 21/22. Six holding registers (0-5) with random fluctuation every 2s, register 10 writable for light control.

## Architecture

### Thread layout

```
Main thread:   AppManager (orchestrator) + QML UI rendering
Worker 1:      ModbusTcpClient — blocking libmodbus calls (connect/read/write)
Worker 2:      DatabaseManager — buffer + batch SQLite INSERT
```

All cross-thread calls are signal/slot. AppManager signals → ModbusTcpClient/DatabaseManager slots via AutoConnection → QueuedConnection because sender and receiver threads differ.

### Data flow

```
QML Slider          → AppManager::setProgressbar()
                    → writeValueByName() → write queue (VIP, preempts reads)
                    → emit threadWriteRegisters → ModbusTcpClient (thread 1)
                    → modbus_write_register

pollingTimer (50ms) → time-wheel scheduler (each sensor has own intervalMs)
                    → emit threadReadRegisters → ModbusTcpClient (thread 1)
                    → modbus_read_registers → emit dataReceived
                    → AppManager: parse → dispatch via SensorHandler polymorphic table
                    → emit chartPointReady (throttled 3s per sensor)
                    → emit threadSendData → DatabaseManager (thread 2)

DatabaseManager     → QVector<Sample> buffer (max 50)
                    → flush on buffer-full OR 5s timer
                    → transaction + prepared INSERT + commit
                    → auto-delete records >30 days old
```

### Key classes

| Class | Role | Thread |
|-------|------|--------|
| `AppManager` | Central orchestrator: scheduling, write queue, reconnection, watchdog, data routing | Main |
| `ModbusTcpClient` | libmodbus wrapper: connect/read/write + passive disconnect detection + fatal errno check | Worker 1 |
| `DatabaseManager` | Buffered batch INSERT to SQLite, 30-day auto-cleanup | Worker 2 |
| `ModbusParser` | Static util: UInt16/Int16/UInt32/Float32 decoding |
| `SensorHandler` | Abstract base class (strategy pattern) — 6 concrete subclasses for each sensor |
| `ConfigLoader` | JSON config parsing + default template generation (`aquasys` namespace) |
| `Logger` | Custom `qInstallMessageHandler` → file + console output |

### Reconnection mechanism (exponential backoff)

Two-timer design in AppManager:
- `pollingTimer` (50ms): read scheduling only — **stopped** on disconnect
- `reconnectTimer`: retry timer, started on `disconnected_error` signal with exponential backoff

```
disconnected_error → pollingTimer.stop() + reconnectTimer.start(2000)
reconnectTimer.timeout → emit threadConnectDevice(host, port, unitId)
  fail → backoff: interval×2, capped at 30s (2s → 4s → 8s → 16s → 30s)
  success → connected signal → reconnectTimer.stop() + pollingTimer.start() + reset interval to 2s
```

Passive disconnect detection in ModbusTcpClient:
- `isFatalNetworkError()`: checks errno for ECONNRESET/ECONNABORTED/ENOTCONN/EPIPE/EBADF → immediate cleanup + emit `disconnected_error`
- ETIMEDOUT: non-fatal, counted. 3 consecutive failures → cleanup + emit `disconnected_error`
- Success → counter reset to 0
- Signals merged: `errorOccurred` + `disconnected` → single `disconnected_error(const QString &err)` signal

### Watchdog

Separate `watchdogTimer` (10s interval) checks if data was received in last 30 seconds (`m_lastSuccessTime`). Timeout → `emit threadDisconnectDevice()` → existing reconnect chain activates. `m_lastSuccessTime` refreshed on every `dataReceived` and `writeSucceed`.

### Polymorphism (strategy pattern)

`sensorhandler.h/sensorhandler.cpp`:
- Abstract base: `SensorHandler` with `virtual ~SensorHandler() = default`, pure virtual `keyword()`, `update(AppManager*, double)`
- 6 concrete subclasses: `SoilHumidityHandler` (must register before `HumidityHandler` — substring match), `TemperatureHandler`, `HumidityHandler`, `IlluminationHandler`, `GasHandler`, `RaindropHandler`
- Registered in `AppManager::init()` via `QVector<SensorHandler*> m_handlers`
- `dataReceived` dispatches: iterate handlers, `item.name.contains(handler->keyword())` → `handler->update(this, value)` → break
- Cleanup: `qDeleteAll(m_handlers)` in destructor

### Hot reload (two paths)

Path A — File watcher: `QFileSystemWatcher` monitors config.json. On change → reload config → `emit threadDisconnectDevice()` → reconnect chain. Re-adds path after change (editors delete-then-create, inode changes).

Path B — UI trigger: `ConfigPage.qml` has IP/port inputs + "重新连接" button → calls `reconnectWithParams(ip, port)` (Q_INVOKABLE) → updates `m_config.endpoint` + emits property change signals → `emit threadDisconnectDevice()` → reconnect chain.

Q_PROPERTY bridge: `ipAddress`, `port`, `isConnected` exposed to QML for binding.

### QML structure

- `Main.qml` — ApplicationWindow with dark sidebar (`#1a1d23`), `NavButton` component (hover/active states, blue `#1e3a5f` active bg + `#60a5fa` left indicator bar), StackLayout with Loader, connection status indicator (green/red dot)
- `pages/HomePage.qml` — Left: plant image (`src/background.png`) + 6-sensor grid + light slider. Right: 2 ChartViews (Env: temp/f87171, hum/60a5fa, light÷10/facc15; Soil: soil/34d399, gas/fb7185, rain/93c5fd). Custom legends (8×8 colored circles). Single Y-axis 0-100 with data normalization (light÷10). 3-min sliding window. 50-point cap per series.
- `pages/ConfigPage.qml` — Light blue theme (`#eaf3ff`) matching reference project SettingsPage. IP/port TextField + "重新连接" button → `backend.reconnectWithParams()`
- `pages/VideoPage.qml` — Placeholder

### Design patterns & gotchas

**Time-wheel polling scheduler**: `m_nextReadTimes` per address, `m_busyAddresses` as lock to prevent duplicate reads. Write queue (VIP) preempts reads.

**Thread safety**: ModbusTcpClient and DatabaseManager created with `parent = nullptr` to avoid cross-thread parent-child destruction. Manually deleted after `quit()` + `wait()`.

**Signal parameters for QueuedConnection**: Must be value types or const-ref. Non-const references fail at runtime.

**QtCharts needs QApplication + Qt6::Widgets**: Charts QML plugin uses QGraphicsView internally. Missing Widgets → silent failure.

**`qt_add_qml_module`**: `QML_FILES`, `SOURCES`, `RESOURCES`, `IMPORTS` keywords can repeat — CMake's `cmake_parse_arguments(PARSE_ARGV)` handles multiple occurrences as separate groups.

**Config register map**: 6 read-only sensors at addresses 0-5 (scale 0.1, 500ms interval), 1 writable light control at address 10 (scale 1.0). `access: "RO"` vs `"RW"` controls whether the time-wheel scheduler reads that address.

**CMakeLists.txt RESOURCES**: Images referenced by relative paths in QML must be declared in `RESOURCES` within `qt_add_qml_module`.
