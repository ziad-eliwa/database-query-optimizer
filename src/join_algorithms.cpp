#include "join_algorithms.h"
#include <cmath>

// ============================================================================
// Block Nested Loop Join (BNLJ)
// ============================================================================

double BlockNestedLoopJoin::cost(int pages_r, int pages_s, int buffer_size) const {
    // Cost = pages(R) + ceil(pages(R) / B) * pages(S)
    // B is the number of buffer pages available for the outer relation
    double blocks = std::ceil(static_cast<double>(pages_r) / buffer_size);
    return pages_r + blocks * pages_s;
}

std::string BlockNestedLoopJoin::name() const {
    return "BNLJ";
}

// ============================================================================
// Sort-Merge Join (SMJ)
// ============================================================================

double SortMergeJoin::cost(int pages_r, int pages_s, int buffer_size) const {
    // Cost = 4 * (pages(R) + pages(S))
    return 4.0 * (pages_r + pages_s);
}

std::string SortMergeJoin::name() const {
    return "SMJ";
}

// ============================================================================
// Hash Join
// ============================================================================

double HashJoin::cost(int pages_r, int pages_s, int buffer_size) const {
    // Cost = 5 * (pages(R) + pages(S))
    return 5.0 * (pages_r + pages_s);
}

std::string HashJoin::name() const {
    return "Hash Join";
}

// ============================================================================
// Factory function
// ============================================================================

std::vector<std::shared_ptr<JoinAlgorithm>> getAllJoinAlgorithms() {
    return {
        std::make_shared<BlockNestedLoopJoin>(),
        std::make_shared<SortMergeJoin>(),
        std::make_shared<HashJoin>()
    };
}
