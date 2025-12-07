# MyDB - Custom C++ Database Engine

**Author:** Cheng-Han Lin  
**GitHub:** [linlch1203](https://github.com/linlch1203)

## Overview

MyDB is a custom-built relational database management system implemented in C++. It provides a comprehensive backend for executing SQL queries, managing data storage, and performing relational operations. The system is designed to handle complex queries involving joins, aggregations, and grouping, backed by a buffer manager and page-based storage system.

## Features

- **SQL Support:**
  - Parses and executes a subset of SQL.
  - Supports `SELECT`, `FROM`, `WHERE`, `GROUP BY`.
  - Handles complex predicates (AND, OR, NOT, comparisons).
- **Relational Operators:**
  - **Scan:** `LogicalTableScan` for reading data.
  - **Selection:** `RegularSelection` and `BPlusSelection` for filtering.
  - **Join:** Implements `SortMergeJoin` and `ScanJoin` algorithms.
  - **Aggregation:** Supports `SUM`, `AVG`, `CNT` (Count).
- **Storage & Buffer Management:**
  - Page-based storage architecture.
  - LRU (Least Recently Used) Buffer Manager.
  - B+ Tree indexing support.
- **Execution Engine:**
  - Pipeline-based execution model.
  - Logical to Physical operator mapping.

## Project Structure

The project is organized into several modules within the `Main` directory:

- **`Main/SQL`**: SQL Parser (Lexer & Yacc/Bison) and AST generation.
- **`Main/Execution`**: Query execution engine, logical operators (`LogicalTableScan`, `LogicalJoin`), and `SFWQuery` implementation.
- **`Main/RelOps`**: Physical implementations of relational operators (Joins, Aggregates, Selections).
- **`Main/BufferMgr`**: Buffer manager implementation for page caching and replacement.
- **`Main/Catalog`**: Metadata management (Tables, Schemas).
- **`Main/Record`**: Record layout and handling.
- **`Main/DatabaseTable`**: Table data structures, iterators, and sorting.
- **`Main/BPlusTest`**: B+ Tree implementation and tests.
- **`Build/`**: Contains build scripts (`SConstruct`), test data (`TPC-H`), and SQL test scripts.

## Prerequisites

- **C++ Compiler:** `clang++` (recommended) or `g++` supporting C++11 or later.
- **Build System:** `scons` (Software Construction tool).
  - Install via Homebrew (macOS): `brew install scons`
  - Install via pip: `pip install scons`

## Building and Running

The project uses `scons` for building.

1.  **Navigate to the Build directory:**

    ```bash
    cd Build
    ```

2.  **Build the SQL Unit Test:**
    Run `scons` to build the project. The `SConstruct` file is configured to build the SQL Parser/Unit Test module by default (Option 11).

    ```bash
    scons
    ```

    This will compile the source code and generate the `bin/sqlUnitTest` executable.

3.  **Run Queries:**
    You can execute SQL queries by piping them into the `sqlUnitTest` binary.

    - **Run all provided queries:**

      ```bash
      bin/sqlUnitTest catFile . < all_queries.sql
      ```

      The output will be printed to the console. You can redirect it to a file:

      ```bash
      bin/sqlUnitTest catFile . < all_queries.sql > query_results.txt
      ```

    - **Run a specific query:**
      Create a file (e.g., `my_query.sql`) with your SQL statement and run:
      ```bash
      bin/sqlUnitTest catFile . < my_query.sql
      ```

## Testing

The project includes various unit tests for different components (Buffer Manager, Record, B+ Tree, etc.). You can modify the `SConstruct` file to build these specific test modules if needed.

## License

This project is for educational and personal use.
