#ifndef COST_ESTIMATOR_H
#define COST_ESTIMATOR_H

#include "parser.h"
#include "join_algorithms.h"
#include "selectivity_estimator.h"
#include <string>
#include <unordered_map>
#include <memory>

struct JoinCostResult {
    double cost;
    std::string algorithm_name;
    std::shared_ptr<JoinAlgorithm> algorithm;
    int result_pages;
    int result_tuples;
    double selectivity;
};

class CostEstimator {
public:
    explicit CostEstimator(int buffer_size = 3);
    void setSelectivityEstimator(const SelectivityEstimator* estimator);

    JoinCostResult estimateJoinCost(int pages_r, int pages_s,
                                     int tuples_r, int tuples_s,
                                     double selectivity,
                                     const std::string& left_name,
                                     const std::string& right_name,
                                     const std::vector<JoinCondition>& conditions) const;

    JoinCostResult estimateJoinCost(int pages_r, int pages_s) const;

    int getBufferSize() const;

private:
    int buffer_size_;
    std::vector<std::shared_ptr<JoinAlgorithm>> algorithms_;
    const SelectivityEstimator* selectivity_estimator_;
};

#endif // COST_ESTIMATOR_H
