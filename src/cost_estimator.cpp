#include "cost_estimator.h"
#include <limits>

CostEstimator::CostEstimator(int buffer_size)
    : buffer_size_(buffer_size)
    , algorithms_(getAllJoinAlgorithms())
    , selectivity_estimator_(nullptr)
{
}

void CostEstimator::setSelectivityEstimator(const SelectivityEstimator* estimator) {
    selectivity_estimator_ = estimator;
}

JoinCostResult CostEstimator::estimateJoinCost(int pages_r, int pages_s) const {
    JoinCostResult best;
    best.cost = std::numeric_limits<double>::max();

    for (const auto& algo : algorithms_) {
        double c = algo->cost(pages_r, pages_s, buffer_size_);
        if (c < best.cost) {
            best.cost = c;
            best.algorithm_name = algo->name();
            best.algorithm = algo;
        }
    }

    best.result_pages = std::max(1, (pages_r + pages_s) / 2);
    best.result_tuples = 0;
    best.selectivity = 1.0;

    return best;
}

JoinCostResult CostEstimator::estimateJoinCost(int pages_r, int pages_s,
                                               int tuples_r, int tuples_s,
                                               double selectivity,
                                               const std::string& left_name,
                                               const std::string& right_name,
                                               const std::vector<JoinCondition>& conditions) const {
    JoinCostResult best;
    best.cost = std::numeric_limits<double>::max();

    for (const auto& algo : algorithms_) {
        double c = algo->cost(pages_r, pages_s, buffer_size_);
        if (c < best.cost) {
            best.cost = c;
            best.algorithm_name = algo->name();
            best.algorithm = algo;
        }
    }

    best.selectivity = selectivity;

    if (selectivity_estimator_ != nullptr) {
        best.result_tuples = selectivity_estimator_->estimateResultTuples(tuples_r, tuples_s, selectivity);
        best.result_pages = selectivity_estimator_->estimateResultPages(pages_r, pages_s, tuples_r, tuples_s, selectivity);
    } else {
        best.result_tuples = static_cast<int>(static_cast<double>(tuples_r) * static_cast<double>(tuples_s) * selectivity);
        best.result_pages = std::max(1, (pages_r + pages_s) / 2);
    }

    return best;
}

int CostEstimator::getBufferSize() const {
    return buffer_size_;
}
