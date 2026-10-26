#ifndef SKIPLIST_HH
#define SKIPLIST_HH

#include <cstdint>
#include <vector>
#include <random>
#include <utility>
#include <iostream>
#include <unordered_set>
#include <algorithm>

using KeyType = int64_t;

// ============================================================================
// Section 6: Logical-work instrumentation counters
// Compiling with -DENABLE_INSTRUMENTATION enables logical-work counting.
// Default timing builds compile these macros to no-ops (zero overhead).
// ============================================================================
struct PerfCounters {
    uint64_t key_comparisons = 0;
    uint64_t link_traversals = 0;
    uint64_t link_updates = 0;
    uint64_t node_allocations = 0;

    void reset() {
        key_comparisons = 0;
        link_traversals = 0;
        link_updates = 0;
        node_allocations = 0;
    }
};

inline PerfCounters g_counters;

#ifdef ENABLE_INSTRUMENTATION
    #define COUNT_CMP()   (++g_counters.key_comparisons)
    #define COUNT_TRAV()  (++g_counters.link_traversals)
    #define COUNT_UPD()   (++g_counters.link_updates)
    #define COUNT_ALLOC() (++g_counters.node_allocations)
#else
    #define COUNT_CMP()   ((void)0)
    #define COUNT_TRAV()  ((void)0)
    #define COUNT_UPD()   ((void)0)
    #define COUNT_ALLOC() ((void)0)
#endif

// ============================================================================
// SkipList Node & Structural Snapshot Info
// ============================================================================
struct SkipListNode {
    KeyType key;
    std::vector<SkipListNode*> forward;

    // Data node
    SkipListNode(KeyType k, int height) : key(k), forward(height, nullptr) {}

    // Sentinel node
    explicit SkipListNode(int height) : key(0), forward(height, nullptr) {}
};

// Used in tests to verify preservation of node addresses, keys, and heights
struct NodeSnapshot {
    const SkipListNode* addr;
    KeyType key;
    int height;

    bool operator==(const NodeSnapshot& other) const {
        return addr == other.addr && key == other.key && height == other.height;
    }
};

// ============================================================================
// SkipList Class
// ============================================================================
class SkipList {
private:
    SkipListNode* head;      // Sentinel header node
    int maxHeight;           // Maximum allowed height
    std::mt19937_64 rng;     // Dedicated RNG for geometric height sampling

    // Geometric height distribution with promotion probability p = 1/2
    int randomHeight();

public:
    explicit SkipList(uint64_t seed = 42, int max_height = 32);
    ~SkipList();

    // Ban copy semantics to enforce unique ownership of data nodes
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    // Move semantics
    SkipList(SkipList&& other) noexcept;
    SkipList& operator=(SkipList&& other) noexcept;

    // Four required structural kernels (Sections 2 & 4)
    bool search(KeyType k) const;
    bool insert(KeyType k);
    static SkipList ordered_union(SkipList& A, SkipList& B);
    std::pair<SkipList, SkipList> split(KeyType x);

    // Rebuilding baselines for Section 6 (3-point investigation)
    static SkipList ordered_union_rebuilding(SkipList& A, SkipList& B);
    std::pair<SkipList, SkipList> split_rebuilding(KeyType x);

    // Untimed state restoration helper for Google Benchmark (Section 7)
    bool erase_for_restore(KeyType k);

    // Ownership & state helpers
    void reset_to_empty();
    int get_max_height() const { return maxHeight; }

    // Validation & traversal helpers (Section 5)
    std::vector<KeyType> to_vector() const;
    std::vector<NodeSnapshot> get_node_snapshot() const;
    bool check_invariants() const;
    void print() const;
};

// ============================================================================
// Implementation
// ============================================================================

inline SkipList::SkipList(uint64_t seed, int max_height)
    : maxHeight(max_height), rng(seed) {
    head = new SkipListNode(maxHeight);
}

inline SkipList::~SkipList() {
    SkipListNode* current = head;
    while (current != nullptr) {
        SkipListNode* next_node = current->forward[0];
        delete current;
        current = next_node;
    }
    head = nullptr;
}

inline SkipList::SkipList(SkipList&& other) noexcept
    : head(other.head),
      maxHeight(other.maxHeight),
      rng(std::move(other.rng)) {
    other.head = nullptr;
}

inline SkipList& SkipList::operator=(SkipList&& other) noexcept {
    if (this != &other) {
        SkipListNode* current = head;
        while (current != nullptr) {
            SkipListNode* next_node = current->forward[0];
            delete current;
            current = next_node;
        }
        maxHeight = other.maxHeight;
        rng = std::move(other.rng);
        head = other.head;
        other.head = nullptr;
    }
    return *this;
}

inline int SkipList::randomHeight() {
    int height = 1;
    std::uniform_int_distribution<int> coin(0, 1);
    while (height < maxHeight && coin(rng) == 1) {
        height++;
    }
    return height;
}

inline bool SkipList::search(KeyType k) const {
    SkipListNode* current = head;
    for (int i = maxHeight - 1; i >= 0; i--) {
        while (current->forward[i] != nullptr) {
            COUNT_TRAV();
            COUNT_CMP();
            if (current->forward[i]->key < k) {
                current = current->forward[i];
            } else {
                break;
            }
        }
    }

    COUNT_TRAV();
    current = current->forward[0];
    if (current != nullptr) {
        COUNT_CMP();
        if (current->key == k) {
            return true;
        }
    }
    return false;
}

inline bool SkipList::insert(KeyType k) {
    std::vector<SkipListNode*> update(maxHeight, head);
    SkipListNode* current = head;

    for (int i = maxHeight - 1; i >= 0; i--) {
        while (current->forward[i] != nullptr) {
            COUNT_TRAV();
            COUNT_CMP();
            if (current->forward[i]->key < k) {
                current = current->forward[i];
            } else {
                break;
            }
        }
        update[i] = current;
    }

    COUNT_TRAV();
    current = current->forward[0];
    if (current != nullptr) {
        COUNT_CMP();
        if (current->key == k) {
            return false; // Duplicate key: leave set and heights unchanged
        }
    }

    int new_node_height = randomHeight();
    COUNT_ALLOC();
    SkipListNode* new_node = new SkipListNode(k, new_node_height);

    for (int i = 0; i < new_node_height; i++) {
        new_node->forward[i] = update[i]->forward[i];
        update[i]->forward[i] = new_node;
        COUNT_UPD();
        COUNT_UPD();
    }

    return true;
}

inline SkipList SkipList::ordered_union(SkipList& A, SkipList& B) {
    int max_h = std::max(A.maxHeight, B.maxHeight);
    SkipList U(A.rng(), max_h);

    // Find rightmost nodes at each level of A
    std::vector<SkipListNode*> tail_A(A.maxHeight, A.head);
    SkipListNode* current = A.head;

    for (int i = A.maxHeight - 1; i >= 0; i--) {
        while (current->forward[i] != nullptr) {
            COUNT_TRAV();
            current = current->forward[i];
        }
        tail_A[i] = current;
    }

    // Rewire pointers across all levels up to max_h
    for (int i = 0; i < max_h; i++) {
        SkipListNode* a_first = (i < A.maxHeight) ? A.head->forward[i] : nullptr;
        SkipListNode* b_first = (i < B.maxHeight) ? B.head->forward[i] : nullptr;

        if (a_first != nullptr) {
            U.head->forward[i] = a_first;
            COUNT_UPD();
            tail_A[i]->forward[i] = b_first;
            COUNT_UPD();
        } else {
            U.head->forward[i] = b_first;
            COUNT_UPD();
        }
    }

    // Consume A and B: leave them valid, empty, and reusable
    A.reset_to_empty();
    B.reset_to_empty();

    return U;
}

inline std::pair<SkipList, SkipList> SkipList::split(KeyType x) {
    SkipList L(this->rng(), this->maxHeight);
    SkipList R(this->rng(), this->maxHeight);

    std::vector<SkipListNode*> update(maxHeight, head);
    SkipListNode* current = head;

    for (int i = maxHeight - 1; i >= 0; i--) {
        while (current->forward[i] != nullptr) {
            COUNT_TRAV();
            COUNT_CMP();
            if (current->forward[i]->key <= x) {
                current = current->forward[i];
            } else {
                break;
            }
        }
        update[i] = current;
    }

    for (int i = 0; i < maxHeight; i++) {
        if (update[i] == this->head) {
            L.head->forward[i] = nullptr;
            R.head->forward[i] = this->head->forward[i];
            COUNT_UPD();
            COUNT_UPD();
        } else {
            L.head->forward[i] = this->head->forward[i];
            R.head->forward[i] = update[i]->forward[i];
            update[i]->forward[i] = nullptr;
            COUNT_UPD();
            COUNT_UPD();
            COUNT_UPD();
        }
    }

    this->reset_to_empty();
    return {std::move(L), std::move(R)};
}

// ============================================================================
// Rebuilding Baselines (Traverse, insert fresh, free old nodes)
// ============================================================================

inline std::pair<SkipList, SkipList> SkipList::split_rebuilding(KeyType x) {
    SkipList L(this->rng(), this->maxHeight);
    SkipList R(this->rng(), this->maxHeight);

    SkipListNode* curr = head->forward[0];
    while (curr != nullptr) {
        COUNT_TRAV();
        COUNT_CMP();
        if (curr->key <= x) {
            L.insert(curr->key);
        } else {
            R.insert(curr->key);
        }
        curr = curr->forward[0];
    } // might be O(nlogn), insert O(logn) + Iteration O(n)

    // Release consumed data nodes from S
    curr = head->forward[0];
    while (curr != nullptr) {
        SkipListNode* next = curr->forward[0];
        delete curr;
        curr = next;
    }
    this->reset_to_empty();

    return {std::move(L), std::move(R)};
}

inline SkipList SkipList::ordered_union_rebuilding(SkipList& A, SkipList& B) {
    int max_h = std::max(A.maxHeight, B.maxHeight);
    SkipList U(A.rng(), max_h);

    SkipListNode* curr = A.head->forward[0];
    while (curr != nullptr) {
        COUNT_TRAV();
        U.insert(curr->key);
        curr = curr->forward[0];
    }

    curr = B.head->forward[0];
    while (curr != nullptr) {
        COUNT_TRAV();
        U.insert(curr->key);
        curr = curr->forward[0];
    }

    // Release consumed data nodes from A and B
    curr = A.head->forward[0];
    while (curr != nullptr) {
        SkipListNode* next = curr->forward[0];
        delete curr;
        curr = next;
    }
    A.reset_to_empty();

    curr = B.head->forward[0];
    while (curr != nullptr) {
        SkipListNode* next = curr->forward[0];
        delete curr;
        curr = next;
    }
    B.reset_to_empty();

    return U;
}

// ============================================================================
// Helpers for State Restoration, Traversal & Invariants
// ============================================================================

inline bool SkipList::erase_for_restore(KeyType k) {
    std::vector<SkipListNode*> update(maxHeight, head);
    SkipListNode* current = head;

    for (int i = maxHeight - 1; i >= 0; i--) {
        while (current->forward[i] != nullptr && current->forward[i]->key < k) {
            current = current->forward[i];
        }
        update[i] = current;
    }

    current = current->forward[0];
    if (current == nullptr || current->key != k) {
        return false;
    }

    int h = static_cast<int>(current->forward.size());
    for (int i = 0; i < h; i++) {
        update[i]->forward[i] = current->forward[i];
    }
    delete current;
    return true;
}

inline void SkipList::reset_to_empty() {
    if (head != nullptr) {
        for (int i = 0; i < maxHeight; i++) {
            head->forward[i] = nullptr;
        }
    }
}

inline std::vector<KeyType> SkipList::to_vector() const {
    std::vector<KeyType> res;
    if (head == nullptr) return res;
    SkipListNode* curr = head->forward[0];
    while (curr != nullptr) {
        res.push_back(curr->key);
        curr = curr->forward[0];
    }
    return res;
}

inline std::vector<NodeSnapshot> SkipList::get_node_snapshot() const {
    std::vector<NodeSnapshot> snap;
    if (head == nullptr) return snap;
    SkipListNode* curr = head->forward[0];
    while (curr != nullptr) {
        snap.push_back({curr, curr->key, static_cast<int>(curr->forward.size())});
        curr = curr->forward[0];
    }
    return snap;
}

inline bool SkipList::check_invariants() const {
    if (head == nullptr || static_cast<int>(head->forward.size()) != maxHeight) {
        return false;
    }

    // 1. Check level 0: absence of cycles, valid heights, strictly increasing keys
    std::unordered_set<const SkipListNode*> level0_nodes;
    const SkipListNode* curr = head->forward[0];
    while (curr != nullptr) {
        if (level0_nodes.count(curr)) {
            return false; // Cycle detected
        }
        level0_nodes.insert(curr);

        int h = static_cast<int>(curr->forward.size());
        if (h < 1 || h > maxHeight) {
            return false; // Invalid node height
        }

        const SkipListNode* next = curr->forward[0];
        if (next != nullptr && curr->key >= next->key) {
            return false; // Keys must be strictly increasing
        }
        curr = next;
    }

    // 2. Check upper levels (1 .. maxHeight - 1):
    //    - Valid height for level i
    //    - Node belongs to level 0
    //    - Keys are strictly increasing
    //    - Level i is a subsequence of level i - 1
    for (int i = 1; i < maxHeight; i++) {
        const SkipListNode* c = head->forward[i];
        const SkipListNode* prev_below = head->forward[i - 1];

        while (c != nullptr) {
            if (static_cast<int>(c->forward.size()) <= i) {
                return false;
            }
            if (!level0_nodes.count(c)) {
                return false;
            }

            const SkipListNode* next = c->forward[i];
            if (next != nullptr && c->key >= next->key) {
                return false;
            }

            // Subsequence check: advance in level (i - 1) until we find c
            while (prev_below != nullptr && prev_below != c) {
                prev_below = prev_below->forward[i - 1];
            }
            if (prev_below == nullptr) {
                return false; // c was not found in order at level (i - 1)
            }
            prev_below = prev_below->forward[i - 1]; // Step past c for the next iteration

            c = next;
        }
    }

    return true;
}

inline void SkipList::print() const {
    std::cout << "\n***** SkipList *****\n";
    for (int i = 0; i < maxHeight; i++) {
        SkipListNode* node = this->head->forward[i];
        std::cout << "Level " << i << ": ";
        while (node != nullptr) {
            std::cout << node->key << "; ";
            node = node->forward[i];
        }
        std::cout << "\n";
    }
}

#endif // SKIPLIST_HH