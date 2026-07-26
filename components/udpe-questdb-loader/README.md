# UDPE QuestDB Loader

QuestDB loader component for UDPE pipelines. Implements the `DataLoader` concept from
[`udpe-core`](../../core/udpe-core): serializes any broker-normalized trade record
satisfying `QuestDBLoadable` to InfluxDB Line Protocol (ILP) and writes it to QuestDB
over a raw TCP socket.

## Features

- **Line Protocol over TCP** — connects directly to QuestDB's ILP port (9009)
- **Retry with reconnect** — failed sends trigger a reconnect and retry, up to
  `retry_attempts`
- **Broker-agnostic** — `load()` accepts any type satisfying `QuestDBLoadable` (the
  minimal common trade-record shape); platform-specific fields are expected to be
  normalized away upstream, in the `DataTransformer` stage
- **Raw ILP escape hatch** — `write()` still accepts an already-serialized ILP string,
  for callers that build their own line

## Usage

```cpp
#include <questdb_loader.hpp>

udpe::questdb::QuestDBConfig config;
config.host = "localhost";
config.port = 9009;
config.table = "trades_stream";
config.connection_timeout_ms = 5000;
config.retry_attempts = 3;

udpe::questdb::QuestDBLoader<MyTradeRecord> loader;
if (loader.initialize(config)) {
    loader.load(trade_record);
}
```

## Dependencies

- [`udpe-core`](../../core/udpe-core) — pipeline concepts
- POSIX sockets (Linux/macOS)

## Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Status

Prototype stage — part of the [Anti-Abuse System](../../README.md) architecture.

## License

MIT — see [LICENSE](../../LICENSE).
