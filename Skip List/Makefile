# 编译器设置 (macOS 默认推荐使用 clang++)
CXX = clang++

# 1. 基础配置：所有版本通用的标准和警告
BASE_FLAGS = -std=c++17 -Wall -Wextra

# 2. 性能测试配置 (Release & Benchmark)：极致优化，绝对禁止 Sanitizer
OPT_FLAGS = $(BASE_FLAGS) -O3 -DNDEBUG

# 3. 正确性检查配置 (Debug & Test)：开启调试信息和 ASan 内存检查
DEBUG_FLAGS = $(BASE_FLAGS) -O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer

# Google Benchmark Apple Silicon Mac 的正确路径
INCLUDES = -I/opt/homebrew/include
LDFLAGS = -L/opt/homebrew/lib -lbenchmark -lpthread

# 文件与目标
SRCS = main.cpp
HEADERS = skiplist.hh
TARGET_RELEASE = skiplist_bench
TARGET_DEBUG = skiplist_sanitized
TARGET_TEST = skiplist_test
TARGET_TES_COUNTER = skiplist_count_test
TARGET_BENCHMARK = benchmark_skiplist

# 伪目标声明
.PHONY: all release debug clean run run-debug test test_counters bench

# 默认构建 Release 版本
all: release

# ---------------------------------------------------------
# 1. Google Benchmark 性能测算
# ---------------------------------------------------------
$(TARGET_BENCHMARK): benchmark_skiplist.cpp $(HEADERS)
	$(CXX) $(OPT_FLAGS) $(INCLUDES) benchmark_skiplist.cpp -o $(TARGET_BENCHMARK) $(LDFLAGS)

bench: $(TARGET_BENCHMARK)
	./$(TARGET_BENCHMARK) --benchmark_out=results.json --benchmark_out_format=json

# ---------------------------------------------------------
# 2. 自动化正确性测试 (使用 ASan)
# ---------------------------------------------------------
test: $(HEADERS) test.cpp
	$(CXX) $(DEBUG_FLAGS) test.cpp -o $(TARGET_TEST)
	./$(TARGET_TEST)

# ---------------------------------------------------------
# 3. 逻辑工作量统计测试 (开启宏 + 使用 ASan)
# ---------------------------------------------------------
test_counters: test_counters.cpp $(HEADERS)
	$(CXX) $(DEBUG_FLAGS) -DENABLE_INSTRUMENTATION test_counters.cpp -o $(TARGET_TES_COUNTER)
	./$(TARGET_TES_COUNTER)

# ---------------------------------------------------------
# 4. 其他常规目标 (Release & Debug)
# ---------------------------------------------------------
release: $(SRCS) $(HEADERS)
	$(CXX) $(OPT_FLAGS) $(INCLUDES) $(SRCS) -o $(TARGET_RELEASE) $(LDFLAGS)

debug: $(SRCS) $(HEADERS)
	$(CXX) $(DEBUG_FLAGS) $(INCLUDES) $(SRCS) -o $(TARGET_DEBUG) $(LDFLAGS)

run: release
	./$(TARGET_RELEASE)

run-debug: debug
	./$(TARGET_DEBUG)

# ---------------------------------------------------------
# 清理编译产物 (确保清理干净所有生成的二进制文件和 json)
# ---------------------------------------------------------
clean:
	rm -f $(TARGET_RELEASE) $(TARGET_DEBUG) $(TARGET_TEST) $(TARGET_TES_COUNTER) $(TARGET_BENCHMARK) results.json