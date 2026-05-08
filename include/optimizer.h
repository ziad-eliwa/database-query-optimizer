#ifndef OPTIMIZER_H
#define OPTIMIZER_H

#include "parser.h"
#include "cost_estimator.h"
#include "selectivity_estimator.h"
#include <string>
#include <vector>
#include <unordered_map>

struct JoinStep {
    std::string left_name;
    std::string right_name;
    std::string algorithm_name;
    double cost;
    int result_pages;
    int result_tuples;
    double selectivity;
};

struct OptimizationResult {
    std::vector<JoinStep> steps;
    double total_cost;
    double time_ms;
};

class JoinOptimizer {
public:
    virtual ~JoinOptimizer() = default;

    virtual OptimizationResult optimize(
        const std::unordered_map<std::string, TableInfo>& tables,
        const std::vector<std::string>& query_tables,
        const std::vector<JoinCondition>& conditions,
        const CostEstimator& estimator,
        const SelectivityEstimator& selectivity_estimator
    ) = 0;

    virtual std::string name() const = 0;
};

class GreedyOptimizer : public JoinOptimizer {
public:
    OptimizationResult optimize(
        const std::unordered_map<std::string, TableInfo>& tables,
        const std::vector<std::string>& query_tables,
        const std::vector<JoinCondition>& conditions,
        const CostEstimator& estimator,
        const SelectivityEstimator& selectivity_estimator
    ) override;

    std::string name() const override;
};

class SelingerOptimizer : public JoinOptimizer {
public:
    OptimizationResult optimize(
        const std::unordered_map<std::string, TableInfo>& tables,
        const std::vector<std::string>& query_tables,
        const std::vector<JoinCondition>& conditions,
        const CostEstimator& estimator,
        const SelectivityEstimator& selectivity_estimator
    ) override;

    std::string name() const override;
};

#endif // OPTIMIZER_H
