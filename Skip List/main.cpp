#include <iostream>
#include <benchmark/benchmark.h>
#include <string>

static void BM_StringCreation(benchmark::State& state) {
  for (auto _ : state) {
    std::string empty_string = "hello benchmark";
    
    // 屏障1：告诉编译器“我正在使用这个变量，绝对不要把它优化掉”
    benchmark::DoNotOptimize(empty_string);
    
    // 屏障2：告诉编译器“内存状态可能已改变，强制从内存刷新，不要依赖寄存器缓存”
    benchmark::ClobberMemory(); 
  }
}
BENCHMARK(BM_StringCreation);

BENCHMARK_MAIN();

