# Custom Memory Allocator — C++20

A custom memory management system implemented from scratch in C++20, featuring a bump allocator, an implicit free-list allocator, memory fragmentation analysis, heap validation, and an interactive command-line interface.

The project explores the internal workings of dynamic memory allocation, object lifetime management, memory reuse, and allocator design trade-offs without relying on standard allocation functions for individual allocations within the managed heap.

## Features

### Bump Allocator

- Sequential memory allocation.
- O(1) raw memory allocation.
- Configurable memory alignment.
- Typed memory allocation using templates.
- In-place object construction using `std::construct_at`.
- Object lifetime management and destructor tracking.
- Type-erased destructor callbacks.
- Exception-safe object construction and allocation rollback.
- Bulk memory reclamation through reset.
- Memory usage and capacity tracking.

### Implicit Free-List Allocator

- First-fit allocation strategy.
- In-place block metadata.
- Individual memory deallocation.
- Reuse of previously freed memory.
- Dynamic block splitting.
- Forward and bidirectional block coalescing.
- Double-free detection.
- Invalid pointer detection.
- Heap integrity validation.
- Internal and external fragmentation analysis.

### Memory Statistics

The implicit free-list allocator tracks:

- Total heap capacity.
- Allocated and requested bytes.
- Available free memory.
- Metadata overhead.
- Unusable memory.
- Largest and smallest free blocks.
- Internal and external fragmentation.
- Memory utilization.
- Peak allocated memory.
- Total allocation requests.
- Successful and failed allocations.
- Total deallocations.
- Block splits and coalesces.
- Total and average number of blocks searched.

### Interactive CLI

The command-line interface allows users to interact directly with both allocator implementations.

Users can:

- Select an allocator.
- Configure heap capacity.
- Create named arrays.
- Store and retrieve values.
- Display array contents.
- Inspect memory addresses.
- Deallocate individual arrays when supported.
- Reset the managed heap.
- Monitor memory usage and fragmentation statistics.

Supported data types:

| Type | Description |
|---|---|
| `int` | Integer |
| `float` | Single-precision floating-point number |
| `double` | Double-precision floating-point number |
| `char` | Single character |

The actual array data resides directly in memory managed by the custom allocator. Standard C++ containers are used separately for CLI bookkeeping and allocation records.

## Architecture

```text
                   User Input
                       |
                       v
               Interactive CLI
                       |
                       v
              Allocation Registry
                       |
              Allocation Interface
                       |
          +------------+------------+
          |                         |
          v                         v
    Bump Allocator          Implicit Free-List
                                 Allocator
          |                         |
          +------------+------------+
                       |
                       v
                 Backing Memory
```

Both allocators operate on a fixed-size, externally supplied contiguous memory region.

The CLI owns the backing memory using RAII, while the allocator implementations manage allocations within that region.

### Bump Allocator

The bump allocator maintains an offset into a contiguous memory region. Each allocation advances the offset after accounting for alignment requirements.

```text
+----------+---------+----------+----------------+
| Object A | Padding | Object B |   Free Memory  |
+----------+---------+----------+----------------+
                                ^
                              Offset
```

Allocation involves:

1. Validating the requested size and alignment.
2. Calculating the required alignment padding.
3. Checking available capacity.
4. Returning the aligned memory address.
5. Advancing the allocation offset.

Individual allocations cannot be freed. The entire memory region can be reclaimed using `reset()`.

For objects constructed through the allocator's typed construction interface, destructor callbacks are tracked to support object lifetime management.

### Implicit Free-List Allocator

The implicit allocator maintains block headers within the managed memory region. Each header contains metadata describing its corresponding memory block.

```text
+--------+---------+--------+---------+--------+---------+
| Header | Used    | Header | Free    | Header | Used    |
+--------+---------+--------+---------+--------+---------+
```

Allocation searches through physical blocks until a sufficiently large free block is found.

#### Block Splitting

When a free block is larger than the requested allocation, it can be divided into an allocated block and a smaller free block, provided the remaining space is sufficient.

```text
Before allocation:

+--------+----------------------------------+
| Header |          Free Memory             |
+--------+----------------------------------+

After allocation:

+--------+-------------+--------+-----------+
| Header |  Allocated  | Header |   Free    |
+--------+-------------+--------+-----------+
```

#### Block Coalescing

During deallocation, physically adjacent free blocks are merged to reduce external fragmentation.

```text
Before coalescing:

+--------+-------------+--------+-------------+
| Header |    Free     | Header |    Free     |
+--------+-------------+--------+-------------+

After coalescing:

+--------+------------------------------------+
| Header |           Free Memory              |
+--------+------------------------------------+
```

Bidirectional coalescing allows the allocator to merge free blocks with both preceding and succeeding physical neighbors.

## Project Structure

```text
memory-allocator/
├── memory-allocator/
│   ├── include/
│   │   ├── allocator_cli.hpp
│   │   ├── bump_allocator.hpp
│   │   └── implicit_allocator.hpp
│   │
│   ├── src/
│   │   ├── allocator_cli.cpp
│   │   ├── bump_allocator.cpp
│   │   ├── heap_validation.cpp
│   │   ├── implicit_allocator.cpp
│   │   ├── main.cpp
│   │   └── statistics.cpp
│   │
│   ├── tests/
│   │   ├── bump_allocator_tests.cpp
│   │   └── implicit_allocator_test.cpp
│   │
│   └── CMakeLists.txt
│
├── memory-allocator.slnx
├── .gitignore
└── README.md
```

### Source File Responsibilities

| File | Responsibility |
|---|---|
| `bump_allocator.hpp` | Bump allocator interface and template implementations |
| `bump_allocator.cpp` | Raw allocation, alignment, reset and memory accounting |
| `implicit_allocator.hpp` | Implicit allocator interface and block metadata |
| `implicit_allocator.cpp` | Allocation, deallocation, splitting and coalescing |
| `statistics.cpp` | Memory accounting and fragmentation statistics |
| `heap_validation.cpp` | Heap integrity and consistency validation |
| `allocator_cli.hpp` | CLI interface and allocation registry |
| `allocator_cli.cpp` | Command parsing and interactive memory operations |
| `main.cpp` | Application entry point |
| `bump_allocator_tests.cpp` | Bump allocator tests |
| `implicit_allocator_test.cpp` | Implicit allocator tests and stress workloads |
| `CMakeLists.txt` | Library, application and test build configuration |

## Build Instructions

### Requirements

- C++20-compatible compiler.
- CMake 3.20 or later.
- Ninja for the Ninja-based build instructions.
- GCC/MinGW, Clang, or Microsoft Visual C++.

Run all build commands from the repository root.

### Windows — GCC/MinGW and Ninja

Ensure GCC, CMake and Ninja are installed and available in the system PATH.

Configure the project:

```powershell
cmake -S memory-allocator -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

Build the project:

```powershell
cmake --build build
```

Run the interactive application:

```powershell
.\build\allocator_cli.exe
```

### Windows — Visual Studio/MSVC

Open a Visual Studio Developer PowerShell and configure the project using an installed Visual Studio CMake generator.

For example, with Visual Studio 2022:

```powershell
cmake -S memory-allocator -B build-msvc -G "Visual Studio 17 2022"
```

Build the project:

```powershell
cmake --build build-msvc --config Debug
```

Run the application:

```powershell
.\build-msvc\Debug\allocator_cli.exe
```

Use the generator corresponding to your installed Visual Studio version. Available generators can be listed using:

```powershell
cmake --help
```

### Linux

Configure and build:

```bash
cmake -S memory-allocator -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

Run the application:

```bash
./build/allocator_cli
```

The project uses standard C++20 and CMake. However, Linux compatibility has not yet been independently verified.

### CMake Targets

| Target | Description |
|---|---|
| `memory_allocator` | Core allocator library |
| `allocator_cli` | Interactive command-line application |
| `memory_allocator_tests` | Bump allocator test executable |
| `implicit_test` | Implicit allocator test executable |

To build only the CLI:

```bash
cmake --build build --target allocator_cli
```

## CLI Commands

| Command | Description |
|---|---|
| `create <name> <type> <count>` | Create a named array |
| `set <name> <index> <value>` | Modify an array element |
| `get <name> <index>` | Retrieve an array element |
| `display <name>` | Display the entire array |
| `delete <name>` | Deallocate an array in implicit allocator mode |
| `list` | List active allocations and memory addresses |
| `stats` | Display memory statistics |
| `reset` | Release all active allocations |
| `help` | Display available commands |
| `exit` | Exit the application |

Array indices are zero-based. Newly created arrays are value-initialized.

Individual deallocation is available only in implicit free-list allocator mode. In bump allocator mode, memory must be reclaimed using `reset`.

### Example Session

```text
====================================
      CUSTOM MEMORY ALLOCATOR
====================================

Select allocator:
1. Bump Allocator
2. Implicit Free List Allocator

Choice: 2
Enter heap capacity in bytes: 1024

Allocator initialized successfully.

allocator> create numbers int 5
Array 'numbers' created.
Requested memory: 20 bytes

allocator> set numbers 0 10
numbers[0] = 10

allocator> set numbers 1 20
numbers[1] = 20

allocator> set numbers 2 30
numbers[2] = 30

allocator> display numbers
numbers = [10, 20, 30, 0, 0]

allocator> get numbers 1
numbers[1] = 20

allocator> create prices double 3
Array 'prices' created.
Requested memory: 24 bytes

allocator> set prices 0 99.5
prices[0] = 99.5

allocator> display prices
prices = [99.5, 0, 0]

allocator> delete numbers
Array 'numbers' deallocated successfully.

allocator> reset
All allocations released.

allocator> exit
Exiting allocator.
```

### Input Validation

The CLI includes checks for:

- Duplicate allocation names.
- Unsupported data types.
- Invalid array sizes.
- Array size multiplication overflow.
- Out-of-bounds array access.
- Invalid numeric input.
- Nonexistent allocations.
- Unsupported individual deallocation.
- Insufficient allocator capacity.

## Allocator Comparison

| Property | Bump Allocator | Implicit Free-List Allocator |
|---|---|---|
| Raw allocation complexity | O(1) | O(n) worst case |
| Individual deallocation | Not supported | Supported |
| Memory reuse | After reset | After deallocation |
| Block splitting | No | Yes |
| Block coalescing | No | Yes |
| Per-block metadata | Not required | Required |
| External fragmentation from individual frees | Not applicable | Possible |
| Object lifetime tracking | Supported through typed construction | Caller-managed |
| Thread safety | No | No |
| Allocation strategy | Sequential | First-fit |

Here, `n` represents the number of physical memory blocks in the implicit allocator.

The bump allocator's constant-time complexity applies to raw memory allocation. Typed object construction also incurs constructor execution and destructor bookkeeping costs.

## Memory Accounting and Fragmentation

### Memory Accounting

The implicit allocator accounts for the entire managed memory region using:

```text
Total capacity =
    Allocated payload bytes
  + Free payload bytes
  + Metadata bytes
  + Unusable bytes
```

This relationship provides an important invariant for heap validation.

### Internal Fragmentation

Internal fragmentation occurs when an allocated block contains more payload space than the user originally requested.

This can result from alignment requirements or insufficient remaining space to split a block.

```text
Internal fragmentation bytes =
    Allocated bytes - Requested bytes
```

```text
Internal fragmentation (%) =
    (Internal fragmentation bytes / Allocated bytes) × 100
```

### External Fragmentation

External fragmentation occurs when available memory is divided into multiple noncontiguous free blocks.

An allocation may fail even when the total available memory exceeds the requested size because no individual free block is sufficiently large.

```text
External fragmentation (%) =
    (1 - Largest free block / Total free bytes) × 100
```

### Memory Utilization

Memory utilization measures the proportion of total heap capacity occupied by requested user data.

```text
Memory utilization (%) =
    (Requested bytes / Total capacity) × 100
```

Fragmentation ratios are reported as zero when their respective denominators are zero.

## Testing

The project includes independent test executables for both allocator implementations.

### Bump Allocator Tests

- Basic memory allocation.
- Memory alignment.
- Capacity exhaustion.
- Memory accounting.
- Zero-sized allocations.
- Invalid constructor arguments.
- Exact-capacity allocation.
- Reset functionality.
- Typed memory allocation.
- Object construction and destruction.
- Exception safety.

### Implicit Free-List Allocator Tests

- Basic memory allocation.
- Individual deallocation.
- Memory reuse.
- Block splitting.
- Forward coalescing.
- Bidirectional coalescing.
- Heap integrity validation.
- Corrupted heap detection.
- Unaligned heap capacity.
- Internal fragmentation.
- External fragmentation.
- Memory statistics.
- Randomized allocation and deallocation.
- Complete heap recovery.

### Run All Tests

For Ninja or other single-configuration generators:

```bash
ctest --test-dir build --output-on-failure
```

For the Visual Studio generator:

```powershell
ctest --test-dir build-msvc -C Debug --output-on-failure
```

### Run Individual Tests on Windows

```powershell
.\build\memory_allocator_tests.exe
```

```powershell
.\build\implicit_test.exe
```

### Run Individual Tests on Linux

```bash
./build/memory_allocator_tests
```

```bash
./build/implicit_test
```

Use Debug builds when running the test suite because the tests rely on `assert`, which may be disabled in Release builds.

## Randomized Stress-Test Results

The implicit free-list allocator was evaluated using a randomized workload consisting of 10,000 allocation and deallocation operations.

The workload exercises memory reuse, block splitting, coalescing, fragmentation, allocation failures, and heap recovery.

### Workload Summary

| Metric | Result |
|---|---:|
| Total operations | 10,000 |
| Allocation requests | 5,995 |
| Successful allocations | 5,894 |
| Failed allocations | 101 |
| Allocation success rate | 98.32% |
| Peak allocated memory | 950,424 bytes |
| Total block splits | 4,531 |
| Total block coalesces | 2,154 |
| Average blocks searched per allocation request | 750.443 |
| Internal fragmentation before final recovery | 1.20% |
| External fragmentation before final recovery | 98.60% |
| Memory utilization before final recovery | 88.96% |
| Complete heap recovery | Passed |

### Fragmentation Progression

| Operations | Internal Fragmentation | External Fragmentation | Utilization | Failed Allocations |
|---:|---:|---:|---:|---:|
| 1,000 | 1.05% | 1.06% | 11.64% | 0 |
| 2,000 | 1.07% | 1.72% | 22.56% | 0 |
| 3,000 | 1.11% | 2.91% | 29.10% | 0 |
| 4,000 | 1.09% | 3.94% | 39.47% | 0 |
| 5,000 | 1.14% | 6.10% | 48.36% | 0 |
| 6,000 | 1.19% | 8.64% | 57.03% | 0 |
| 7,000 | 1.16% | 12.86% | 66.34% | 0 |
| 8,000 | 1.16% | 21.78% | 77.02% | 0 |
| 9,000 | 1.16% | 60.01% | 87.13% | 0 |
| 10,000 | 1.20% | 98.60% | 88.96% | 101 |

### Observations

#### Internal Fragmentation

Internal fragmentation remained relatively low throughout the randomized workload, ranging from approximately 1.05% to 1.20%.

This indicates relatively low payload waste from alignment and block splitting under the tested allocation pattern.

#### External Fragmentation

External fragmentation increased significantly as memory utilization approached capacity.

At the end of the workload, external fragmentation reached approximately 98.60%, meaning the largest contiguous free block represented only about 1.40% of the total available free payload memory.

This demonstrates a fundamental limitation of contiguous memory allocation under fragmented workloads.

The allocation failures may be attributable to fragmentation, capacity exhaustion, or both.

#### Allocation Search Overhead

The allocator inspected an average of 750.443 blocks per allocation request.

This highlights the linear traversal overhead of an implicit free-list allocator, particularly when the heap contains a large number of allocated and free blocks.

#### Heap Recovery

Despite the fragmentation accumulated during the workload, complete heap recovery was verified after releasing all active allocations.

This demonstrates successful block coalescing and memory recovery for the tested workload.

These results characterize allocator behavior under a particular randomized workload. They are not general performance guarantees or timing benchmarks against production allocators.

## Technical Concepts

This project explores fundamental C++ and systems programming concepts, including:

### C++ Language Features

- Raw pointers and pointer arithmetic.
- `std::byte` and raw memory representation.
- `sizeof` and `alignof`.
- Templates and variadic templates.
- Perfect forwarding.
- Type erasure through function pointers.
- RAII and resource ownership.
- Smart pointers.
- Object lifetime management.
- In-place construction and destruction.
- Exception safety.
- Const correctness.

### Memory Management

- Contiguous memory allocation.
- Memory alignment and padding.
- In-place block metadata.
- First-fit allocation.
- Block splitting.
- Bidirectional coalescing.
- Memory reuse.
- Internal and external fragmentation.
- Memory utilization.
- Heap integrity and invariants.

### Software Engineering

- Modular C++ project architecture.
- Separation of interfaces and implementations.
- Independent library and executable targets.
- Interactive command parsing.
- Defensive input validation.
- Unit testing.
- Randomized stress testing.
- Time and space complexity analysis.
- CMake-based build configuration.
- Automated test execution using CTest.

## Limitations

- Both allocators operate on a fixed-size backing memory region.
- The allocator implementations are single-threaded.
- The bump allocator does not support individual deallocation.
- The implicit allocator requires linear traversal of physical blocks.
- The implicit allocator can experience substantial external fragmentation under high-utilization workloads.
- The implicit allocator uses first-fit allocation without segregated size classes.
- The CLI supports fixed-size arrays of primitive data types.
- CLI bookkeeping and destructor records may use standard library allocations outside the managed heap.
- The project does not replace the system allocator or globally override `malloc`, `free`, `operator new`, or `operator delete`.
- Performance against production-grade allocators has not been benchmarked.

This project is intended as an educational systems programming implementation rather than a production-grade memory allocator.

## Technologies

- C++20
- C++ Standard Library
- CMake
- CTest
- Ninja
- GCC / MinGW
- Microsoft Visual Studio

## Author

**Anurag Gupta**