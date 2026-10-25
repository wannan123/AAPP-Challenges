#include "skiplist.hh"
#include <cassert>
#include <climits>
#include <cstdint>
#include <iostream>
#include <limits>
#include <set>
#include <vector>
#include <algorithm>

// Helper: Compare SkipList contents and invariants against std::set reference
void verify_against_set(const SkipList& sl, const std::set<KeyType>& ref) {
    assert(sl.check_invariants());
    std::vector<KeyType> actual = sl.to_vector();
    std::vector<KeyType> expected(ref.begin(), ref.end());
    assert(actual == expected);
}

// ----------------------------------------------------------------------------
// Bullet 1: Empty & singleton inputs, duplicates, present/absent searches,
//           and signed 64-bit boundary keys without sentinel collisions.
// ----------------------------------------------------------------------------
void test_basic_and_boundaries() {
    std::cout << "[1/5] Running basic & 64-bit boundary tests...\n";
    SkipList sl(12345, 32);
    std::set<KeyType> ref;

    // Empty list checks
    verify_against_set(sl, ref);
    assert(!sl.search(0));
    assert(!sl.search(42));
    assert(!sl.search(std::numeric_limits<int64_t>::min()));
    assert(!sl.search(std::numeric_limits<int64_t>::max()));

    // Singleton test
    assert(sl.insert(42));
    ref.insert(42);
    verify_against_set(sl, ref);
    assert(sl.search(42));
    assert(!sl.search(41));
    assert(!sl.search(43));

    // Duplicate insertion test: must return false and preserve existing node & height
    auto snap_before = sl.get_node_snapshot();
    assert(!sl.insert(42));
    auto snap_after = sl.get_node_snapshot();
    assert(snap_before == snap_after);
    verify_against_set(sl, ref);

    // Signed 64-bit boundary keys (INT64_MIN, -1, 0, 1, INT64_MAX)
    const std::vector<KeyType> boundary_keys = {
        std::numeric_limits<int64_t>::min(),
        std::numeric_limits<int64_t>::min() + 1,
        -1, 0, 1,
        std::numeric_limits<int64_t>::max() - 1,
        std::numeric_limits<int64_t>::max()
    };

    for (KeyType k : boundary_keys) {
        assert(sl.insert(k));
        ref.insert(k);
        verify_against_set(sl, ref);
        assert(sl.search(k));
        // Duplicate check on boundary keys
        assert(!sl.insert(k));
    }
}

// ----------------------------------------------------------------------------
// Bullet 2: Split before all keys, after all keys, and at stored/absent keys.
//           Union with empty operands, unequal sizes, and different heights.
// ----------------------------------------------------------------------------
void test_split_and_union_boundaries() {
    std::cout << "[2/5] Running split & union boundary tests...\n";

    // Helper lambda to build a list and reference set
    auto make_list = [](const std::vector<KeyType>& keys, uint64_t seed, int max_h = 32) {
        SkipList s(seed, max_h);
        for (KeyType k : keys) s.insert(k);
        return s;
    };

    std::vector<KeyType> base_keys = {10, 20, 30, 40, 50};

    // 1. Split before all keys (pivot = 5)
    {
        SkipList s = make_list(base_keys, 101);
        auto [L, R] = s.split(5);
        verify_against_set(s, {}); // Consumed input must be empty and valid
        verify_against_set(L, {});
        verify_against_set(R, {10, 20, 30, 40, 50});
    }

    // 2. Split after all keys (pivot = 60)
    {
        SkipList s = make_list(base_keys, 102);
        auto [L, R] = s.split(60);
        verify_against_set(s, {});
        verify_against_set(L, {10, 20, 30, 40, 50});
        verify_against_set(R, {});
    }

    // 3. Split at exact stored key (pivot = 30) and between keys (pivot = 35)
    for (KeyType pivot : {30, 35}) {
        SkipList s = make_list(base_keys, 103);
        auto [L, R] = s.split(pivot);
        verify_against_set(s, {});
        verify_against_set(L, {10, 20, 30});
        verify_against_set(R, {40, 50});
    }

    // 4. Split on empty list
    {
        SkipList empty_s(104);
        auto [L, R] = empty_s.split(0);
        verify_against_set(empty_s, {});
        verify_against_set(L, {});
        verify_against_set(R, {});
    }

    // 5. Union with empty operands (both empty, left empty, right empty)
    {
        SkipList e1(105), e2(106);
        SkipList u_empty = SkipList::ordered_union(e1, e2);
        verify_against_set(u_empty, {});
        verify_against_set(e1, {});
        verify_against_set(e2, {});

        SkipList non_empty = make_list({1, 2, 3}, 107);
        SkipList u_left = SkipList::ordered_union(e1, non_empty);
        verify_against_set(u_left, {1, 2, 3});
        verify_against_set(non_empty, {});

        SkipList u_right = SkipList::ordered_union(u_left, e2);
        verify_against_set(u_right, {1, 2, 3});
        verify_against_set(u_left, {});
    }

    // 6. Union with very unequal sizes and different maxHeight configurations
    {
        SkipList small_list(201, 8);   // maxHeight = 8, size = 3
        SkipList large_list(202, 32);  // maxHeight = 32, size = 2000
        std::set<KeyType> expected;

        for (KeyType k : {1, 2, 3}) {
            small_list.insert(k);
            expected.insert(k);
        }
        for (KeyType k = 100; k < 2100; ++k) {
            large_list.insert(k);
            expected.insert(k);
        }

        SkipList U = SkipList::ordered_union(small_list, large_list);
        assert(U.get_max_height() == 32);
        verify_against_set(U, expected);
        verify_against_set(small_list, {});
        verify_against_set(large_list, {});
    }
}

// ----------------------------------------------------------------------------
// Bullet 3: ordered_union(split(S, x)) restores original set;
//           independent modification of split outputs; reuse of consumed inputs;
//           preservation of node addresses and heights.
// ----------------------------------------------------------------------------
void test_ownership_and_structural_preservation() {
    std::cout << "[3/5] Running ownership, reuse & node-preservation tests...\n";

    SkipList S(777, 32);
    std::set<KeyType> ref;
    for (KeyType k = 1; k <= 200; ++k) {
        S.insert(k * 10);
        ref.insert(k * 10);
    }

    // Record exact node addresses, keys, and heights before split
    auto original_snapshot = S.get_node_snapshot();

    // Perform structural split at pivot = 1000
    auto [L, R] = S.split(1000);
    verify_against_set(S, {});

    // Verify node addresses and heights in L and R match original_snapshot
    auto snap_L = L.get_node_snapshot();
    auto snap_R = R.get_node_snapshot();
    std::vector<NodeSnapshot> combined_snap = snap_L;
    combined_snap.insert(combined_snap.end(), snap_R.begin(), snap_R.end());
    assert(combined_snap == original_snapshot);

    // Verify ordered_union(L, R) restores the exact original set & node addresses
    SkipList restored = SkipList::ordered_union(L, R);
    verify_against_set(restored, ref);
    assert(restored.get_node_snapshot() == original_snapshot);
    verify_against_set(L, {});
    verify_against_set(R, {});

    // Reuse consumed inputs (S, L, R) to confirm they remain valid and functional
    assert(S.insert(999));
    verify_against_set(S, {999});
    assert(L.insert(-50));
    verify_against_set(L, {-50});
    assert(R.insert(50));
    verify_against_set(R, {50});

    // Split restored again and modify both outputs independently
    auto [L2, R2] = restored.split(1000);
    std::set<KeyType> ref_L, ref_R;
    for (KeyType k : ref) {
        if (k <= 1000) ref_L.insert(k);
        else ref_R.insert(k);
    }

    // Modify L2 with new keys (including keys > 1000) and verify R2 is unaffected
    L2.insert(5000);
    ref_L.insert(5000);
    L2.insert(5);
    ref_L.insert(5);

    R2.insert(15);
    ref_R.insert(15);
    R2.insert(9999);
    ref_R.insert(9999);

    verify_against_set(L2, ref_L);
    verify_against_set(R2, ref_R);
}

// ----------------------------------------------------------------------------
// Bullet 4: Run >= 1,000 mixed operations for each of 3 documented seeds,
//           including repeated split/union sequences, checked against std::set.
// ----------------------------------------------------------------------------
void test_random_mixed_operations() {
    std::cout << "[4/5] Running >= 1,000 mixed operations across 3 documented seeds...\n";

    // Three documented seeds as required by Section 5
    const std::vector<uint64_t> seeds = {202601, 202602, 202603};
    const int num_ops = 1500; // Exceeds the 1,000 minimum requirement

    for (uint64_t seed : seeds) {
        std::mt19937_64 op_rng(seed ^ 0xABCDEF1234567890ULL);
        SkipList sl(seed, 24);
        std::set<KeyType> ref;

        std::uniform_int_distribution<int> op_dist(0, 99);
        std::uniform_int_distribution<KeyType> key_dist(-5000, 5000);

        for (int step = 0; step < num_ops; ++step) {
            int op = op_dist(op_rng);
            KeyType k = key_dist(op_rng);

            if (op < 45) {
                // 45%: Insert
                bool r1 = sl.insert(k);
                bool r2 = ref.insert(k).second;
                assert(r1 == r2);
            } else if (op < 75) {
                // 30%: Search
                bool r1 = sl.search(k);
                bool r2 = (ref.find(k) != ref.end());
                assert(r1 == r2);
            } else if (op < 90) {
                // 15%: Split -> verify both halves -> ordered_union back
                auto snap_before = sl.get_node_snapshot();
                auto [L, R] = sl.split(k);

                // Verify consumed sl is empty
                verify_against_set(sl, {});

                std::set<KeyType> ref_L, ref_R;
                for (KeyType x : ref) {
                    if (x <= k) ref_L.insert(x);
                    else ref_R.insert(x);
                }
                verify_against_set(L, ref_L);
                verify_against_set(R, ref_R);

                // Verify union restores the set and preserves exact node addresses
                sl = SkipList::ordered_union(L, R);
                verify_against_set(sl, ref);
                assert(sl.get_node_snapshot() == snap_before);
            } else {
                // 10%: Multi-way Split (into 3 parts), insert into middle, union all back
                KeyType k1 = key_dist(op_rng);
                KeyType k2 = key_dist(op_rng);
                if (k1 > k2) std::swap(k1, k2);

                auto [L, MidRight] = sl.split(k1);
                auto [M, R] = MidRight.split(k2);

                // Optionally insert a key into the middle range (k1, k2] if possible
                if (k1 + 1 <= k2) {
                    KeyType mid_key = k1 + 1 + (std::abs(k) % (k2 - k1));
                    M.insert(mid_key);
                    ref.insert(mid_key);
                }

                SkipList LM = SkipList::ordered_union(L, M);
                sl = SkipList::ordered_union(LM, R);
                verify_against_set(sl, ref);
            }

            // Periodically run full invariant & content check
            if (step % 50 == 0 || step == num_ops - 1) {
                verify_against_set(sl, ref);
            }
        }
        std::cout << "  -> Seed " << seed << " passed (" << num_ops
                  << " mixed ops, final size = " << ref.size() << ").\n";
    }
}

// ----------------------------------------------------------------------------
// Extra check: Rebuilding baselines (Section 6) correctness
// ----------------------------------------------------------------------------
void test_rebuilding_baselines() {
    std::cout << "[5/5] Testing Section 6 rebuilding baselines...\n";
    SkipList S(999, 20);
    std::set<KeyType> ref_L, ref_R, ref_all;
    for (KeyType k = 1; k <= 100; ++k) {
        S.insert(k);
        ref_all.insert(k);
        if (k <= 50) ref_L.insert(k);
        else ref_R.insert(k);
    }

    auto [L, R] = S.split_rebuilding(50);
    verify_against_set(S, {});
    verify_against_set(L, ref_L);
    verify_against_set(R, ref_R);

    SkipList U = SkipList::ordered_union_rebuilding(L, R);
    verify_against_set(L, {});
    verify_against_set(R, {});
    verify_against_set(U, ref_all);
}

int main() {
    test_basic_and_boundaries();
    test_split_and_union_boundaries();
    test_ownership_and_structural_preservation();
    test_random_mixed_operations();
    test_rebuilding_baselines();

    std::cout << "\nAll automated correctness checks PASSED successfully!\n";
    return 0;
}