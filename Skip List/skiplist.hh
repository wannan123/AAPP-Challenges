#ifndef SKIPLIST_HH
#define SKIPLIST_HH

#include <cstdint>
#include <vector>
#include <random>
#include <iostream>

// 任务书要求：distinct signed 64-bit integer keys
using KeyType = int64_t;

// 节点定义
struct SkipListNode {
    KeyType key;
    // 使用 std::vector 管理前向指针，利用 RAII 简化内存管理，或者使用裸指针数组以追求极限性能。
    // 在这里使用 vector 比较稳妥，方便获取当前节点高度 (forward.size())
    std::vector<SkipListNode*> forward;

    // 构造函数：为数据节点
    SkipListNode(KeyType k, int height) : key(k), forward(height, nullptr) {}
    
    // 构造函数：为 Sentinel (哨兵) 节点，不关心 key
    SkipListNode(int height) : key(0), forward(height, nullptr) {}
};

class SkipList {
private:
    SkipListNode* head;      // 哨兵节点 (Sentinel)
    int maxHeight;           // 当前跳表允许的最大高度 (或硬性上限)
    std::mt19937_64 rng;     // 用于生成几何分布高度的随机数引擎

    // 辅助函数：以 p = 1/2 的概率生成随机高度
    int randomHeight();

public:
    // 构造函数：任务书要求 seeds 必须可配置且可复现
    // 默认高度上限设为 32，足以支撑 2^32 数量级的元素 (O(n) 内存范围内)
    SkipList(uint64_t seed, int max_height = 32);

    // 析构函数：必须严格释放所有自己拥有的数据节点和 Sentinel，且每个节点只能释放一次
    ~SkipList();

    // 禁用拷贝构造和拷贝赋值，防止意外的双重释放 (Double Free) 破坏所有权契约
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    // 允许移动语义 (这对将内部指针转移非常有用)
    SkipList(SkipList&& other) noexcept;
    SkipList& operator=(SkipList&& other) noexcept;

    // ==========================================
    // 任务书要求的四大核心 Kernel
    // ==========================================

    // 1. Search: 返回 k 是否属于 S，不改变 S
    bool search(KeyType k) const;

    // 2. Insert: 仅当 k 不存在时插入，返回是否发生了插入。不能改变已存在节点的高度
    bool insert(KeyType k);

    // 3. Ordered Union: 消耗 A(this) 和 B，返回包含两者所有元素的新跳表
    // 静态方法或友元函数形式更符合 A 和 B 都是输入的语义
    static SkipList ordered_union(SkipList& A, SkipList& B);

    // 4. Split: 消耗 S(this)，返回 L (<= x) 和 R (> x)
    // std::pair 非常适合返回两个独立所有权的新跳表
    std::pair<SkipList, SkipList> split(KeyType x);


    // ==========================================
    // 测试辅助与不变量检查 (Automated correctness checks)
    // ==========================================
    
    // 清空跳表，恢复为 valid, empty and reusable 状态 (供 split/union 消耗时使用)
    void reset_to_empty();

    // 诊断打印
    void print() const;
    
    // 检查不变量 (递增性、子序列合法性、无环等)
    bool check_invariants() const;
};


// 构造函数：用外部传入的 seed 初始化专属的 rng
SkipList::SkipList(uint64_t seed, int max_height) 
    : maxHeight(max_height), rng(seed) {
    
    // 初始化 Sentinel 节点
    head = new SkipListNode(maxHeight);
}

int SkipList::randomHeight(){
    int height = 1;
    std::uniform_int_distribution<int> coin(0, 1);

    while (height < maxHeight && coin(rng) == 1) {
        height++;
    }
    height=(height < maxHeight) ? height : maxHeight;
    return height;
};
#endif // SKIPLIST_HH