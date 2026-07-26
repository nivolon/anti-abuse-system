# UDPE MT4 Extractor

MT4 database extractor component for UDPE pipelines. Implements the `DataExtractor`
concept from [`udpe-core`](../../core/udpe-core): connects to the MT4 SQL database via
ODBC and polls for new/updated trades in the background.

## Features

- **ODBC connection** — direct connection to the MT4 SQL Server database
- **Background polling** — non-blocking extraction on a configurable interval
- **Ticket-based cursor** — tracks `last_processed_ticket` to avoid re-reading old rows
- **Typed trade model** (`TradeData`) — open/closed trades and balance operations
  (`isOpenTrade`, `isClosedTrade`, `isBalanceOperation`)

## Usage

```cpp
#include <mt4_extractor.hpp>

udpe::mt4::MT4Config config;
config.connection_string = "DRIVER={SQL Server};SERVER=mt4-server;DATABASE=MT4;";
config.polling_interval_ms = 1000;
config.trades_table = "MT4_TRADES";

udpe::mt4::MT4Extractor extractor;
if (extractor.initialize(config)) {
    extractor.setDataCallback([](const udpe::mt4::TradeData& trade) {
        std::cout << "Trade: " << trade.ticket << " " << trade.symbol << std::endl;
    });
    extractor.startBackgroundProcessing();
}
```

## Dependencies

- [`udpe-core`](../../core/udpe-core) — pipeline concepts
- unixODBC

## Build

```bash
sudo apt-get install unixodbc-dev
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

## Status

Prototype stage — part of the [Anti-Abuse System](../../README.md) architecture.

## License

MIT — see [LICENSE](../../LICENSE).
