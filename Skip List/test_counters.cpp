#include "skiplist.hh"
#include <iostream>

int main() {
    SkipList S(42, 32);

    for (int i = 0; i < 1000; i++) {
        S.insert(i);
    }

    std::cout << "--- Instrumentation Test ---\n";

    // ==========================================
    // test 1：Search(500)
    // ==========================================
    g_counters.reset();  
    
    bool found = S.search(500);
    
    std::cout << "Search(500) Result: " << (found ? "Found" : "Not Found") << "\n"
              << "  Key Comparisons: " << g_counters.key_comparisons << "\n"
              << "  Link Traversals: " << g_counters.link_traversals << "\n\n";

    // ==========================================
    // test  Split(500) 
    // ==========================================
    g_counters.reset();  
    
    auto [L, R] = S.split(500);
    
    std::cout << "Split(500) Logical Work:\n"
              << "  Key Comparisons: " << g_counters.key_comparisons << "\n"
              << "  Link Traversals: " << g_counters.link_traversals << "\n"
              << "  Pointer Updates: " << g_counters.link_updates << "\n"
              << "  New Allocations: " << g_counters.node_allocations << " (Should be 0 for structural split)\n\n";

    // ==========================================
    // test 3: Rebuilding Split(500) 
    // ==========================================
    // 
    SkipList restored = SkipList::ordered_union(L, R);
    
    g_counters.reset();  
    
    auto [L_rebuild, R_rebuild] = restored.split_rebuilding(500);
    
    std::cout << "Rebuilding Split(500) Logical Work:\n"
              << "  Key Comparisons: " << g_counters.key_comparisons << "\n"
              << "  Link Traversals: " << g_counters.link_traversals << "\n"
              << "  Pointer Updates: " << g_counters.link_updates << "\n"
              << "  New Allocations: " << g_counters.node_allocations << " (Should be 1000)\n";

    return 0;
}