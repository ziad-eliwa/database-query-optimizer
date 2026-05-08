#ifndef JOIN_ALGORITHMS_H
#define JOIN_ALGORITHMS_H

#include <string>
#include <memory>
#include <vector>

/**
 * @brief Abstract base class for join algorithms (Strategy Pattern).
 *
 * Each concrete join algorithm implements the cost() method to
 * compute the I/O cost of joining two relations with given page counts.
 */
class JoinAlgorithm {
public:
    virtual ~JoinAlgorithm() = default;

    /**
     * @brief Compute the I/O cost of joining two relations.
     * @param pages_r Number of pages in relation R (outer).
     * @param pages_s Number of pages in relation S (inner).
     * @param buffer_size Number of available buffer pages.
     * @return Estimated I/O cost in number of page accesses.
     */
    virtual double cost(int pages_r, int pages_s, int buffer_size) const = 0;

    /**
     * @brief Get the name of the join algorithm.
     * @return Algorithm name string.
     */
    virtual std::string name() const = 0;
};

/**
 * @brief Block Nested Loop Join (BNLJ).
 *
 * Cost formula: pages(R) + ceil(pages(R) / B) * pages(S)
 * where B is the buffer size (number of pages available for the outer relation).
 */
class BlockNestedLoopJoin : public JoinAlgorithm {
public:
    double cost(int pages_r, int pages_s, int buffer_size) const override;
    std::string name() const override;
};

/**
 * @brief Sort-Merge Join (SMJ).
 *
 * Cost formula: 3 * (pages(R) + pages(S))
 * Assumes that both relations need to be sorted and then merged.
 */
class SortMergeJoin : public JoinAlgorithm {
public:
    double cost(int pages_r, int pages_s, int buffer_size) const override;
    std::string name() const override;
};

/**
 * @brief Hash Join.
 *
 * Cost formula: 3 * (pages(R) + pages(S))
 * Assumes a partitioning phase followed by a matching phase.
 */
class HashJoin : public JoinAlgorithm {
public:
    double cost(int pages_r, int pages_s, int buffer_size) const override;
    std::string name() const override;
};

/**
 * @brief Factory that returns all available join algorithm strategies.
 * @return A vector of shared pointers to JoinAlgorithm instances.
 */
std::vector<std::shared_ptr<JoinAlgorithm>> getAllJoinAlgorithms();

#endif // JOIN_ALGORITHMS_H
