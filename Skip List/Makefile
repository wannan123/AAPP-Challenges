# 编译器设置 (macOS 默认推荐使用 clang++)
CXX = clang++
# 强制使用 C++17 标准，并开启严格的警告以保证代码质量
CXXFLAGS = -std=c++17 -O2 -g -Wall -Wextra -fsanitize=address,undefined

# Google Benchmark Apple Silicon Mac 的正确路径
INCLUDES = -I/opt/homebrew/include
LDFLAGS = -L/opt/homebrew/lib -lbenchmark -lpthread

# 文件与目标
SRCS = main.cpp
HEADERS = skiplist.hh
TARGET_RELEASE = skiplist_bench
TARGET_DEBUG = skiplist_sanitized
TARGET_TEST = skiplist_test


# 伪目标声明
.PHONY: all release debug clean
.PHONY: all release debug clean run run-debug test

# 默认构建 Release 版本
all: release

# ---------------------------------------------------------
# 1. 性能测试版本 (Release)
# ---------------------------------------------------------
release: CXXFLAGS += -O3 -DNDEBUG
release: $(TARGET_RELEASE)

$(TARGET_RELEASE): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRCS) -o $(TARGET_RELEASE) $(LDFLAGS)

# ---------------------------------------------------------
# 3. 运行指令
# ---------------------------------------------------------
# 编译并运行 Release 版本 (用于 Google Benchmark 性能测算)
run: release
	./$(TARGET_RELEASE)

# 编译并运行 Debug 版本 (用于跑 1000 次混合操作测试和 Valgrind/Sanitizer)
run-debug: debug
	./$(TARGET_DEBUG)

test: $(HEADERS) test.cpp
	$(CXX) $(CXXFLAGS) -g -O0 -fsanitize=address -fsanitize=undefined test.cpp -o $(TARGET_TEST)
	./$(TARGET_TEST)

# ---------------------------------------------------------
# 2. 自动化正确性与内存检查版本 (Debug + Sanitizers)
# ---------------------------------------------------------
debug: CXXFLAGS += -g -O0 -fsanitize=address -fsanitize=undefined -fno-omit-frame-pointer
debug: $(TARGET_DEBUG)

$(TARGET_DEBUG): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $(SRCS) -o $(TARGET_DEBUG) $(LDFLAGS)

# 清理编译产物
clean:
	rm -f $(TARGET_RELEASE) $(TARGET_DEBUG)