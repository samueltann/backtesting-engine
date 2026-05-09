# Repository Guidelines

## Project Structure & Module Organization

This repository contains a C++20 event-driven backtesting MVP. Public headers live in `include/backtest/` and implementation files live in `src/`. The reusable engine is built as `backtest_core`; `src/main.cpp` provides the `backtest_cli` executable. Tests are in `tests/`, with the current suite in `tests/backtest_tests.cpp`. Example inputs and strategy notes live under `examples/data/` and `examples/strategies/`.

Keep domain boundaries clear: market data parsing belongs in the CSV loader, event ordering in `EventQueue`, execution rules in `ExecutionSimulator`, account state in `Portfolio`, and orchestration in `BacktestEngine`.

## Build, Test, and Development Commands

- `cmake -S . -B build`: configure the CMake build directory.
- `cmake --build build`: compile `backtest_core`, `backtest_cli`, and `backtest_tests`.
- `ctest --test-dir build --output-on-failure`: run the test suite after a CMake build.
- `./build/backtest_cli examples/data/sample_ohlcv.csv 100000 10`: run the sample buy-and-hold backtest.

If CMake is unavailable, use the direct `clang++ -std=c++20 -Wall -Wextra -Wpedantic -Iinclude ...` compile path only as a local fallback, not as the documented project workflow.

## Coding Style & Naming Conventions

Use C++20, four-space indentation, and standard-library-first implementations. Keep headers self-contained with `#pragma once`. Use `snake_case` for functions, variables, and filenames; use `PascalCase` for classes and structs; use scoped enums such as `OrderSide::Buy`. Prefer small classes with explicit responsibilities and deterministic behavior over hidden global state.

Compile with `-Wall -Wextra -Wpedantic` and fix warnings before opening a PR.

## Testing Guidelines

The current tests use a lightweight in-repo harness registered with CTest. Add tests to `tests/backtest_tests.cpp` or split into new `*_tests.cpp` files as the project grows. Cover parsing errors, event ordering, execution rejection/fill behavior, portfolio accounting, and full backtest flows with deterministic fixtures.

Every behavior change should include at least one unit or integration test and should run with `ctest --test-dir build --output-on-failure`.

## Commit & Pull Request Guidelines

There is no existing commit history yet. Start with concise imperative commit subjects, optionally scoped, for example `engine: add pending order execution` or `tests: cover sell fill accounting`.

Pull requests should include a short summary, test commands run, linked issues if applicable, and sample CLI output when user-visible behavior changes. Keep PRs focused on one engine concern at a time.

## Agent-Specific Instructions

Preserve deterministic replay semantics. Do not bypass the event queue for new engine behavior unless the architecture is explicitly changed. Avoid committing generated build artifacts from `build/`.
