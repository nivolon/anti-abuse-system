# UDPE Core — Unified Data Processing Engine

Header-only C++20 framework for building type-safe, composable ETL pipelines with zero
runtime overhead. Pipeline stages (extractor → transforms → loader) are checked against
C++20 concepts at compile time, then assembled into a single `DataPipeline`.

## Features

- **Type-safe pipeline composition** — `DataExtractor`, `DataTransformer`, `DataLoader`
  concepts (`include/udpe/pipeline_concepts.hpp`) enforce the correct interface on each
  component at compile time.
- **Zero runtime overhead** — pipeline wiring is resolved at compile time; no virtual
  dispatch between stages.
- **Header-only** — drop the headers in and include them, no linking step.

## Quick Start

```cpp
#include <udpe/udpe_core.hpp>

// Components implementing the DataExtractor / DataTransformer / DataLoader concepts
class MyExtractor { /* ... */ };
class MyTransform { /* ... */ };
class MyLoader { /* ... */ };

auto pipeline = udpe::PipelineBuilder::create<MyExtractor, MyLoader, MyTransform>();

MyExtractorConfig extractor_config;
MyLoaderConfig loader_config;
MyTransformConfig transform_config;

if (pipeline.initialize(extractor_config, loader_config, transform_config)) {
    pipeline.getExtractor().startBackgroundProcessing();
}
```

## Installation

### CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    udpe-core
    GIT_REPOSITORY https://github.com/nivolon/udpe-core.git
    GIT_TAG main
)
FetchContent_MakeAvailable(udpe-core)

target_link_libraries(your_target udpe::core)
```

## Where this fits

`udpe-core` defines the pipeline contract only. Concrete extractors/transforms/loaders
live in separate components (see [`components/`](../../components)) and are assembled
into a runnable ETL binary by [`udpe-builder`](../../builder/udpe-builder).

## Status

Prototype stage — part of the [Anti-Abuse System](../../README.md) architecture.

## License

MIT — see [LICENSE](../../LICENSE).
