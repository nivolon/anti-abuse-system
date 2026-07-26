# Anti-Abuse System

A multi-source violation and risk-detection platform for prop-trading firms, covering
MT4, MT5, cTrader and DXTrade. It watches trading activity across brokers and flags
rule violations, scores risk, and detects abusive behavioral patterns — with each
broker's data and configuration fully isolated (multi-tenant).

## Problem

Prop-trading firms need to detect account abuse (e.g. arbitrage, latency exploitation,
prohibited strategies) across several trading platforms at once, each with its own data
shape and connection method, without hardcoding platform-specific logic into every
detector or duplicating infrastructure per broker.

## Approach

The system separates **data ingestion** from **detection logic** via a plugin
architecture, and separates **pipeline assembly** from **pipeline execution** via a
build-time compiler:

1. **[`core/udpe-core`](core/udpe-core)** — a header-only C++20 framework (Unified Data
   Processing Engine) defining the `DataExtractor` / `DataTransformer` / `DataLoader`
   concepts that every pipeline stage must satisfy, checked at compile time.
2. **[`components/`](components)** — concrete pipeline stages built against those
   concepts: an MT4 extractor (ODBC) and a QuestDB loader (Line Protocol over TCP), with
   the same pattern extending to MT5 / cTrader / DXTrade and other sinks.
3. **[`builder/udpe-builder`](builder/udpe-builder)** — a meta-compiler that reads a YAML
   pipeline definition, resolves the named components, and compiles them into a single
   static ETL executable — no runtime plugin loading, no dependency hell per deployment.
4. **[`mvp/`](mvp)** — a reference deployment wiring the pieces together end-to-end:
   MT4 (MySQL) as the source, an ETL binary built by `udpe-builder`, and QuestDB as the
   analytical store.
5. **[`tools/db-perf-test`](tools/db-perf-test)** — the benchmark suite used to validate
   the QuestDB choice against alternatives (ClickHouse) under realistic trading-data
   workloads (see [docs/architecture.md](docs/architecture.md#database-selection)).

On top of the ingestion layer sits the detection design described in
[docs/detectors.md](docs/detectors.md): three independent processing engines (violation,
risk scoring, pattern detection), each consuming the same source-tagged data.

## Status

**Architecture + MVP implementation. Prototype stage — not production-hardened.**
The core framework, build tooling, and one full source→sink pipeline (MT4 → QuestDB)
are implemented and runnable; the detection engines and additional platform
connectors (MT5, cTrader, DXTrade) are specified in the architecture docs but not
yet built out.

## Documentation

- [Architecture Overview](docs/architecture.md) — engines, plugin system, multi-tenant
  isolation, data flow
- [Detection Components](docs/detectors.md) — violation / risk-scoring / pattern-detection
  plugin design
- [API Reference](docs/api-reference.md) — REST API for broker & configuration management
- [Data Processing Engine](docs/data-processing-engine.md) — UDPE internals
- [Input Plugin / Output Handler](docs/input-plugin-output-handler.md) — plugin interface spec
- [Diagrams](docs/diagrams) — data flow and framework architecture (Mermaid)

## Repository Layout

```
anti-abuse-system/
├── docs/               Architecture & design documentation
├── core/udpe-core/     Header-only C++20 pipeline framework
├── builder/            YAML → static executable meta-compiler
├── components/         Extractor/loader implementations (MT4, QuestDB)
├── mvp/                Reference docker-compose deployment
└── tools/db-perf-test/ Database benchmark suite (QuestDB vs ClickHouse)
```

## License

MIT — see [LICENSE](LICENSE).
