# Cost-Based Query Optimizer CLI

A command-line cost-based query optimizer implemented in C++. This tool analyzes simplified SQL queries and determines the optimal join ordering using two different optimization strategies:

- **Greedy Optimizer** — Left-deep greedy join ordering that picks the cheapest join at each step.
- **Selinger Optimizer** — Dynamic programming algorithm that considers all subsets of tables to find the globally optimal join order.

## Features

- Parses simplified SQL queries (`SELECT * FROM ... WHERE ...`)
- Simulates a fixed-size buffer pool for I/O cost estimation
- **Selectivity and Cardinality Estimation** — Uses join column cardinalities to estimate join selectivity, making join order affect intermediate result sizes
- Evaluates three join algorithms and automatically selects the cheapest:
  - **Block Nested Loop Join (BNLJ)**: `pages(R) + ⌈pages(R)/B⌉ × pages(S)`
  - **Sort-Merge Join (SMJ)**: `3 × (pages(R) + pages(S))`
  - **Hash Join**: `3 × (pages(R) + pages(S))`
- Compares Greedy vs Selinger optimizer results with cost analysis
- Reports execution time for each optimizer

## Design Patterns

- **Strategy Pattern** for optimizers: Abstract `JoinOptimizer` base class with `GreedyOptimizer` and `SelingerOptimizer` subclasses.
- **Strategy Pattern** for join algorithms: Abstract `JoinAlgorithm` base class with `BlockNestedLoopJoin`, `SortMergeJoin`, and `HashJoin` subclasses.

## Project Structure

```
query-optimizer/
├── CMakeLists.txt               # Build configuration
├── main.cpp                     # CLI entry point
├── include/
│   ├── parser.h                 # Query parser & data loader
│   ├── buffer_pool.h            # Buffer pool simulator
│   ├── selectivity_estimator.h  # Selectivity/cardinality estimation
│   ├── cost_estimator.h         # Cost estimation engine
│   ├── optimizer.h              # Optimizer base class & implementations
│   ├── join_algorithms.h         # Join algorithm strategies
│   └── reporter.h               # CLI output formatter
├── src/
│   ├── parser.cpp
│   ├── buffer_pool.cpp
│   ├── selectivity_estimator.cpp
│   ├── cost_estimator.cpp
│   ├── greedy_optimizer.cpp
│   ├── selinger_optimizer.cpp
│   ├── join_algorithms.cpp
│   └── reporter.cpp
└── data/
    └── tables.txt               # Table metadata
```

## Build Instructions

### Prerequisites

- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- CMake 3.14 or higher

### Building

```bash
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

## Usage

```bash
./query-optimizer --query "SQL_QUERY" [--buffer SIZE] [--data PATH]
```

### Options

| Option     | Description                                | Default           |
|------------|--------------------------------------------|-------------------|
| `--query`  | SQL query string (required)                | —                 |
| `--buffer` | Buffer pool size in pages                  | 3                 |
| `--data`   | Path to table metadata file                | `data/tables.txt` |

### Example

```bash
./query-optimizer --query "SELECT * FROM A, B, C, D WHERE A.id = B.id AND B.id = C.id AND C.id = D.id" --buffer 3
```

### Sample Output

```
Query: SELECT * FROM A, B, C, D WHERE A.id = B.id AND B.id = C.id AND C.id = D.id
Buffer Pool Size: 3 pages

Table Statistics:
  A: 100 pages, 1000 tuples
  B: 100 pages, 1000 tuples
  C: 100 pages, 1000 tuples
  D: 100 pages, 1000 tuples

--- Greedy Optimizer ---
Step 1: Join A ⋈ B  | Algorithm: SMJ       | Cost: 800 I/Os  | Selectivity: 0.0100 | Result: 1000 pages, 10000 tuples
Step 2: Join C ⋈ AB | Algorithm: SMJ       | Cost: 4400 I/Os | Selectivity: 0.0010 | Result: 1000 pages, 10000 tuples
Step 3: Join D ⋈ ABC| Algorithm: SMJ       | Cost: 4400 I/Os | Selectivity: 0.0001 | Result: 100 pages, 1000 tuples
Total Cost: 10400 I/Os
Time: 0.278ms

--- Selinger Optimizer ---
Step 1: Join C ⋈ D  | Algorithm: SMJ       | Cost: 800 I/Os  | Selectivity: 0.0001 | Result: 10 pages, 100 tuples
Step 2: Join CD ⋈ E | Algorithm: BNLJ      | Cost: 410 I/Os  | Selectivity: 0.0001 | Result: 1 pages, 10 tuples
Step 3: Join CDE ⋈ B| Algorithm: BNLJ      | Cost: 101 I/Os  | Selectivity: 0.0010 | Result: 1 pages, 10 tuples
Step 4: Join BCDE ⋈ A| Algorithm: BNLJ     | Cost: 101 I/Os  | Selectivity: 0.0100 | Result: 10 pages, 100 tuples
Total Cost: 1412 I/Os
Time: 0.832ms

--- Comparison ---
Greedy Cost:   10400 I/Os
Selinger Cost: 1412 I/Os
Difference:    86.4% (Selinger is cheaper)
```

## Table Metadata Format

The `data/tables.txt` file defines table statistics. Each line has the format:

```
TableName num_pages num_tuples join_column_cardinality
```

| Field                   | Description                                      |
|-------------------------|--------------------------------------------------|
| `TableName`            | Name of the table (e.g., "A", "orders")          |
| `num_pages`            | Number of disk pages the table occupies          |
| `num_tuples`           | Number of tuples (rows) in the table            |
| `join_column_cardinality` | Number of distinct values in the join column   |

### Why Cardinality Matters

Higher cardinality in the join column means more unique values → **lower selectivity** → **smaller intermediate results**.

For example:
- **A ⋈ B** with `cardinality=50` has selectivity `1/50 = 0.02` → smaller result
- **C ⋈ D** with `cardinality=1000` has selectivity `1/1000 = 0.001` → even smaller result

This makes join order critical: joining high-cardinality tables first produces smaller intermediates, reducing subsequent join costs.

### Example

```
A 100 1000 50
B 100 1000 100
C 100 1000 1000
D 100 1000 10000
```

## How Selectivity Estimation Works

1. **Selectivity formula**: `selectivity = 1 / max(cardinality_left, cardinality_right)`
2. **Result tuples**: `tuples_R × tuples_S × selectivity`
3. **Result pages**: Derived from result tuples and tuple density

The optimizer uses these estimates to choose join orders that minimize intermediate result sizes, especially important for the Selinger DP algorithm which explores all possible orderings.
