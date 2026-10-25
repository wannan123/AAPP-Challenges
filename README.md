# AAPP-Challenges
This repository contains the Two Challenges for the Advanced Algorithms and Parallel Programming Course (2026-2027) at PoliMi.

We use Google Benchmark for performance testing. 
Please use the commands below to set up the environment:

## For Linux (Build from source)
```bash
git clone [https://github.com/google/benchmark.git](https://github.com/google/benchmark.git)
rm -rf benchmark/build
cmake -E make_directory "benchmark/build"
cmake -E chdir "benchmark/build" cmake -DCMAKE_BUILD_TYPE=Release ..
cmake --build "benchmark/build" --config Release --target install
```
If you use macOS
``` bash
brew install google-benchmark
```
we use maxHeight = 32. because the probability of (1/2)^32 is very low
