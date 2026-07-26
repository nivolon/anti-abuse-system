# UDPE Builder — ETL Process Compiler

Meta-build system that compiles ETL processes from YAML configurations into single
static executables: it reads a pipeline definition, fetches the specified
extractor/transform/loader components, generates a CMake project and `main.cpp` that
wires them together via `udpe-core`, and builds a standalone binary.

## Concept

**Input:** YAML configuration describing an ETL pipeline (extractor, transforms, loader)
**Output:** Single static executable with all components linked in

## Usage

```bash
# Build ETL process from config
udpe-builder --config mt4-to-questdb.yaml --output ./etl-processes/

# Run generated ETL process
./etl-processes/mt4_questdb_etl/mt4_questdb_etl
```

See [`example-configs/mt4-to-questdb-corrected.yaml`](example-configs/mt4-to-questdb-corrected.yaml)
for a full example wiring [`udpe-mt4-extractor`](../../components/udpe-mt4-extractor) to
[`udpe-questdb-loader`](../../components/udpe-questdb-loader).

## Workflow

1. **Parse Config** — read the YAML pipeline configuration
2. **Resolve Components** — fetch specified extractor/transform/loader sources (local path or git)
3. **Generate CMake** — create a build system linking all components against `udpe-core`
4. **Generate main.cpp** — assemble the pipeline
5. **Build** — compile into a single static executable
6. **Package** — optionally produce a Docker image

## Configuration Format

```yaml
name: "data_sync_pipeline"
description: "Sync data between systems"

extractor:
  name: "my-db-extractor"
  source_type: "git"
  config: { ... }

transforms:
  - name: "data-cleaner"
    source_type: "local"
    source_path: "../data-cleaner"

loader:
  name: "api-loader"
  source_type: "git"
  config: { ... }
```

## Dependencies

Fetched automatically via CMake `FetchContent` if not already available:
[yaml-cpp](https://github.com/jbeder/yaml-cpp), [cxxopts](https://github.com/jarro2783/cxxopts).

## Status

Prototype stage — part of the [Anti-Abuse System](../../README.md) architecture.

## License

MIT — see [LICENSE](../../LICENSE).
