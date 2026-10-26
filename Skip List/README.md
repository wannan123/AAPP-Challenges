# AAPP-Challenges

This repository contains the Individual Challenge for the Advanced Algorithms and Parallel Programming Course (2026-2027) at PoliMi.

## 1. Dependencies and Environment Setup

- **C++ Standard**: C++17
- **Compiler**: Clang++ (Apple Silicon) / GCC
- **Google Benchmark**: Used for performance testing.

### Google Benchmark Installation

**For Linux (Build from source)**

```bash
git clone https://github.com/google/benchmark.git
rm -rf benchmark/build
cmake -E make_directory "benchmark/build"
cmake -E chdir "benchmark/build" cmake -DCMAKE_BUILD_TYPE=Release ..
sudo cmake --build "benchmark/build" --config Release --target install
```

**For macOS (Homebrew)**

```bash
brew install google-benchmark
```

## 2. Exact Build and Execution Commands

A `Makefile` is provided to automate the build and execution process.

- **Run Automated Correctness Tests (with Address/UndefinedBehavior Sanitizers):**
    
    ```bash
    make test
    ```
    
- **Run Logical-Work Counter Tests:**
    
    ```bash
    make test_counters
    ```
    
- **Run Google Benchmark (Performance Timing):***(Note: This compiles with `O3` and disables Sanitizers for accurate measurements. It generates `results.json` in the project root.)*
    
    ```bash
    make bench
    ```
    
- **Clean build artifacts:**
    
    ```bash
    make clean
    ```
    

## 3. Configuration and Seeds

- **Height Policy**: The skip list uses independently sampled geometric node heights with a promotion probability of `p = 1/2`.
- **Max Height**: `maxHeight = 32` is configured. The probability of a node reaching this height is `(1/2)^32`, which is practically zero for our tested input scales (up to N = 2^20), ensuring no upper-bound overflows.
- **Documented Seeds**:
    - Correctness Tests (1,500 mixed operations): `202601`, `202602`, `202603`.
    - Benchmark Timing runs: `101`, `202`, `303`.

## 4. Memory-Check Results

The structural operations and rebuilding baselines were thoroughly tested under `-fsanitize=address,undefined`. The test suite completes successfully with **0 memory leaks, 0 dangling pointers, and 0 container overflows**.

## 5. Limitations

**Cache Unfriendliness**: The dynamically allocated nodes in this standard skip list implementation reside at disjoint, unpredictable heap addresses. Traversing the `forward` pointers incurs frequent CPU cache misses. This spatial locality issue constitutes a physical performance bottleneck on modern architectures compared to contiguous memory structures like B-Trees.

## 6. Acknowledgements & Academic Integrity

- **Declaration of Individual Work**: I declare that this project was developed individually. I fully understand and can verify every part of the submitted code and report. No pre-existing skip-list implementation was copied or submitted as my own.
- **Tool Acknowledgements**: An AI assistant (Gemini) was utilized strictly as a development tool to:
    1. Assist in configuring the `Makefile` and resolving Google Benchmark linking/ASan false-positive errors on macOS.
    2. Generate the Python `matplotlib` script used to plot the JSON benchmark data.
    3. Review and polish the academic English phrasing in the final PDF report.