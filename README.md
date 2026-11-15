# Effect Stack

[![checks](https://github.com/TheRevda/effect-stack/actions/workflows/ci.yml/badge.svg)](https://github.com/TheRevda/effect-stack/actions/workflows/ci.yml)

A small C++17 library for temporary gameplay modifiers: haste, exposed armor, stacking damage bonuses, and similar effects.

The aim is to make reapplication and expiration predictable. The library owns active effects; the caller owns time. It does not depend on a game engine or wall-clock timers.

## Build and run

Use CMake 3.20+ and a C++17 compiler.

```console
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On Windows, run `build/Release/effect-demo.exe`. On Linux, run `build/effect-demo`. The demo prints a CSV timeline: two damage stacks, a short haste buff and an armor debuff expire back to the original stats.

## Using the library

```cpp
using namespace effects;
Stats base{40, 600, 10, 300}; // damage, speed, armor, maximum health
Stack effects;
Definition focus{"focus", Stat::Damage, 5, 0, 5, Policy::Stack, 3};
effects.apply(focus);
effects.apply(focus);
auto stats = effects.evaluate(base); // damage = 50
effects.advance(5);
stats = effects.evaluate(base);      // damage = 40 again
```

Base stats are never mutated. Flat modifiers add first; percentage modifiers then add together:

```text
result = max(0, (base + sum(flat * stacks)) * max(0, 1 + sum(percent * stacks)))
```

For a base value of 40, two +5 stacks and a +20% modifier produce 60. Percentages are decimal values: `0.2` means +20%.

## Three reapplication policies

| Policy | Reapplying the same ID |
| --- | --- |
| Refresh | Keeps one stack and resets its duration |
| Stack | Adds a stack up to the cap and resets the shared duration |
| Replace | Replaces the active definition and starts with one stack |

Stacks under one ID share a timer; they do not expire independently. Reapplying at the cap refreshes duration without increasing strength. Changing the meaning of an active ID is rejected unless the new definition uses `Replace`.

`advance(seconds)` returns expired IDs in sorted order. Definitions, time steps and base stats must be finite and within documented implementation bounds. Effects last 0.001–3600 seconds, stack caps are 1–100, and one owner can have at most 256 active IDs. Expiration uses a 1e-9-second tolerance to handle ordinary floating-point accumulation at endpoints.

## What is tested

Tests cover caps, refresh/replacement rules, flat/percentage ordering, expiration endpoints, split time steps, negative stat clamps, invalid inputs, snapshots, removal and capacity. A second CTest checks the demo's final timeline row. CI builds on Windows and Linux with compiler warnings treated as errors.

## What this does not do

This is a single-threaded modifier system, not a complete ability framework. There are no damage-over-time ticks, networking, save serialization, gameplay tags, engine reflection or source/target replication rules. Maximum-health changes are just stat calculations; current-health and healing policies belong to the caller.

Snapshots are copies, so a UI can inspect them without receiving mutable references into the stack. Ordered effect IDs keep accumulation and expiration order predictable; this does not claim bit-identical cross-platform network determinism.

The demo, formulas and test contracts show the current behavior without claiming a private SDK integration.
