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

Qt 6.8.3 MSVC2022 at `your Qt prefix`. Requires Qt modules: Quick, Core, Sql, Charts, Widgets (Charts needs Widgets for QGraphicsView). Full CMake regenerate required after adding new QML imports or when the QtCharts plugin goes missing — don't incremental-build.

### Run

```sh
# Default (localhost:5020)
./build/Desktop_Qt_6_8_3_MSVC2022_64bit-Debug/Qt_Modbus_Project/appQt_Modbus_Project.exe

# With command-line overrides
./appQt_Modbus_Project.exe --ip 192.168.1.100 --port 502
```

Config auto-generated at `%LOCALAPPDATA%/AquaSys/ModbusMonitor/config.json` on first run. Database at same path as `history.db`.

### Hardware simulation

```
ESP32 Modbus TCP Server: sketch_jun6a.ino
```

Arduino IDE. Uses U8g2 SSD1306 128×64 I2C OLED on pins 21/22. Six holding registers (0-5) with realistic random fluctuation every 2s, register 10 writable for light control. Qt project IP → ESP32 WiFi IP, port 502.

## Architecture

```
Thread layout (3 threads):
  Main thread:   AppManager (orchestrator) + QML UI rendering
  Worker 1:      ModbusTcpClient — blocking libmodbus calls (connect/read/write)
  Worker 2:      DatabaseManager — buffer + batch SQLite INSERT

Data flow:
  QML Slider          → AppManager::setProgressbar()
                      → writeValueByName() → write queue
                      → emit threadWriteRegisters → ModbusTcpClient (thread 1)
                      → modbus_write_register

  pollingTimer (50ms) → time-wheel scheduler (each sensor has own intervalMs)
                      → emit threadReadRegisters → ModbusTcpClient (thread 1)
                      → modbus_read_registers → emit dataReceived
                      → AppManager: parse → setTemperature() etc.
                      → emit chartPointReady (throttled 3s per sensor)
                      → emit threadSendData → DatabaseManager (thread 2)

  DatabaseManager     → QVector<Sample> buffer (max 50)
                      → flush on buffer-full OR 5s timer
                      → transaction + prepared INSERT + commit
                      → auto-delete records >30 days old

All cross-thread calls are signal/slot, never direct method calls.
AppManager signals → ModbusTcpClient/DatabaseManager slots via AutoConnection → QueuedConnection because sender and receiver threads differ.
```

### Key classes

| Class | Role | Thread |
|-------|------|--------|
| `AppManager` | Central orchestrator: scheduling, write queue, data routing to QML & SQL | Main |
| `ModbusTcpClient` | libmodbus wrapper: connect/read/write via synchronous calls in worker | Worker 1 |
| `DatabaseManager` | Buffered batch INSERT to SQLite, 30-day auto-cleanup, 5s flush timer | Worker 2 |
| `ModbusParser` | Static util: UInt16/Int16/UInt32/Float32/Float32_CDAB decoding |
| `ConfigLoader` | JSON config parsing + default template generation (`aquasys` namespace) |
| `Logger` | Custom `qInstallMessageHandler` → file + console output |

### Design patterns & gotchas

**Time-wheel polling scheduler**: Each sensor has its own `intervalMs` in config. `m_nextReadTimes` tracks next read deadline per address. `m_busyAddresses` acts as a lock — skips addresses already awaiting a response, preventing duplicate reads. Write queue (VIP) preempts reads.

**QtCharts needs QApplication + Qt6::Widgets**: Failure to link Widgets manifests as QML "Unknown component" errors because the charts QML plugin silently fails to load without QGraphicsView.

**Thread safety**: ModbusTcpClient and DatabaseManager both created with `parent = nullptr` to avoid cross-thread parent-child destruction issues. Manually deleted in AppManager destructor after `quit()` + `wait()` on their threads.

**Signal parameter types for QueuedConnection**: Must be value types or const-ref (copiable). Non-const references fail at runtime with "Cannot queue arguments".

**`qt_add_qml_module` IMPORTS**: When adding QML module dependencies (QtCharts), clean rebuild required. The `QML_FILES` and `SOURCES` keywords can repeat within the call — CMake's `cmake_parse_arguments(PARSE_ARGV)` handles multiple occurrences as separate groups.

### QML structure

- `Main.qml` — ApplicationWindow, sidebar nav, StackLayout with Loader (lazy-load pages)
- `pages/HomePage.qml` — Left: plant image + 6-sensor grid + light slider. Right: 2 ChartViews (Env: temp/hum/light, Soil: soil/gas/rain). Each chart auto-scales DateTimeAxis (3-min sliding window). `backend` exposed as context property for all QML ↔ C++ interaction.
- `pages/ConfigPage.qml` — Placeholder
- `pages/VideoPage.qml` — Placeholder

### Config JSON (auto-generated)

```json
{
  "endpoint": { "host": "127.0.0.1", "port": 5020, "unitId": 1, "timeoutMs": 3000 },
  "items": [
    { "name": "温度", "registerType": "UInt16", "address": 0, "length": 1, "intervalMs": 500, "scale": 0.1, "access": "RO" },
    ...
    { "name": "光照控制", "registerType": "Holding", "address": 10, "length": 1, "intervalMs": 500, "scale": 1.0, "access": "RW" }
  ],
  "rules": [],
  "dataFilePath": "./history_data.db"
}
```

Scale = multiplier applied to raw register value (e.g., register 250 × 0.1 = 25.0°C). `access: "RO"` = read-only sensor, `"RW"` = writable control.

### Known issues

- `m_mutex` in DatabaseManager declared but unused (single-thread serialization via event loop makes it unnecessary)
- `ConfigPage.qml` and `VideoPage.qml` are empty placeholders
- `RuleConfig` struct exists in config but rule engine not implemented
- AppManager's large if-else chain in `dataReceived` — planned polymorphism refactor (sensor factory pattern)
