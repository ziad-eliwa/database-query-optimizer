#include "optimizer.h"
#include <chrono>
#include <algorithm>
#include <limits>
#include <cmath>
#include <map>
#include <set>

struct DPPlan {
    double cost;
    int pages;
    int tuples;
    double selectivity;
    std::vector<JoinStep> steps;
};

static double getSelectivityForTables(
        const std::set<std::string>& set_a,
        const std::set<std::string>& set_b,
        const std::vector<JoinCondition>& conditions,
        const SelectivityEstimator& selectivity_estimator) {
    for (const auto& cond : conditions) {
        if ((set_a.count(cond.left_table) && set_b.count(cond.right_table)) ||
            (set_a.count(cond.right_table) && set_b.count(cond.left_table))) {
            return selectivity_estimator.estimateSelectivity(cond.left_table, cond.left_col,
                                                             cond.right_table, cond.right_col);
        }
    }
    for (const auto& cond : conditions) {
        if (set_a.count(cond.left_table) || set_a.count(cond.right_table) ||
            set_b.count(cond.left_table) || set_b.count(cond.right_table)) {
            return selectivity_estimator.estimateSelectivity(cond.left_table, cond.left_col,
                                                             cond.right_table, cond.right_col);
        }
    }
    return 0.01;
}

static bool setsCanJoin(const std::set<std::string>& set_a,
                        const std::set<std::string>& set_b,
                        const std::vector<JoinCondition>& conditions) {
    for (const auto& cond : conditions) {
        if ((set_a.count(cond.left_table) && set_b.count(cond.right_table)) ||
            (set_a.count(cond.right_table) && set_b.count(cond.left_table)) ||
            (set_b.count(cond.left_table) && set_a.count(cond.right_table)) ||
            (set_b.count(cond.right_table) && set_a.count(cond.left_table))) {
            return true;
        }
    }
    return false;
}

static std::set<std::string> bitmaskToSet(int mask, const std::vector<std::string>& tables) {
    std::set<std::string> result;
    for (size_t i = 0; i < tables.size(); i++) {
        if (mask & (1 << i)) {
            result.insert(tables[i]);
        }
    }
    return result;
}

static std::string buildName(const std::set<std::string>& table_set) {
    std::string name;
    for (const auto& t : table_set) {
        name += t;
    }
    return name;
}

static int estimateTuplesForMask(int mask,
                                  const std::vector<std::string>& tables,
                                  const std::unordered_map<std::string, TableInfo>& tables_info) {
    int tuples = 1;
    for (size_t i = 0; i < tables.size(); i++) {
        if (mask & (1 << i)) {
            tuples *= tables_info.at(tables[i]).num_tuples;
        }
    }
    return tuples;
}

OptimizationResult SelingerOptimizer::optimize(
    const std::unordered_map<std::string, TableInfo>& tables,
    const std::vector<std::string>& query_tables,
    const std::vector<JoinCondition>& conditions,
    const CostEstimator& estimator,
    const SelectivityEstimator& selectivity_estimator)
{
    auto start_time = std::chrono::high_resolution_clock::now();

    int n = static_cast<int>(query_tables.size());
    OptimizationResult result;
    result.total_cost = 0;

    if (n < 2) {
        auto end_time = std::chrono::high_resolution_clock::now();
        result.time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();
        return result;
    }

    int total_subsets = 1 << n;
    std::map<int, DPPlan> dp;

    for (int i = 0; i < n; i++) {
        int mask = 1 << i;
        DPPlan plan;
        plan.cost = 0;
        plan.pages = tables.at(query_tables[i]).num_pages;
        plan.tuples = tables.at(query_tables[i]).num_tuples;
        plan.selectivity = 1.0;
        dp[mask] = plan;
    }

    for (int size = 2; size <= n; size++) {
        for (int mask = 1; mask < total_subsets; mask++) {
            if (__builtin_popcount(mask) != size) continue;

            DPPlan best_plan;
            best_plan.cost = std::numeric_limits<double>::max();

            for (int s1 = (mask - 1) & mask; s1 > 0; s1 = (s1 - 1) & mask) {
                int s2 = mask ^ s1;
                if (s2 == 0 || s1 > s2) continue;

                if (dp.find(s1) == dp.end() || dp.find(s2) == dp.end()) continue;

                std::set<std::string> set1 = bitmaskToSet(s1, query_tables);
                std::set<std::string> set2 = bitmaskToSet(s2, query_tables);
                if (!setsCanJoin(set1, set2, conditions)) continue;

                const DPPlan& plan1 = dp[s1];
                const DPPlan& plan2 = dp[s2];

                double sel = getSelectivityForTables(set1, set2, conditions, selectivity_estimator);

                auto cost_12 = estimator.estimateJoinCost(plan1.pages, plan2.pages, plan1.tuples, plan2.tuples, sel,
                                                          buildName(set1), buildName(set2), conditions);
                auto cost_21 = estimator.estimateJoinCost(plan2.pages, plan1.pages, plan2.tuples, plan1.tuples, sel,
                                                          buildName(set2), buildName(set1), conditions);

                double total_12 = plan1.cost + plan2.cost + cost_12.cost;
                double total_21 = plan1.cost + plan2.cost + cost_21.cost;

                if (total_12 <= total_21 && total_12 < best_plan.cost) {
                    best_plan.cost = total_12;
                    best_plan.pages = cost_12.result_pages;
                    best_plan.tuples = cost_12.result_tuples;
                    best_plan.selectivity = sel;
                    best_plan.steps.clear();
                    best_plan.steps.insert(best_plan.steps.end(), plan1.steps.begin(), plan1.steps.end());
                    best_plan.steps.insert(best_plan.steps.end(), plan2.steps.begin(), plan2.steps.end());
                    JoinStep step;
                    step.left_name = buildName(set1);
                    step.right_name = buildName(set2);
                    step.algorithm_name = cost_12.algorithm_name;
                    step.cost = cost_12.cost;
                    step.result_pages = cost_12.result_pages;
                    step.result_tuples = cost_12.result_tuples;
                    step.selectivity = sel;
                    best_plan.steps.push_back(step);
                }

                if (total_21 < total_12 && total_21 < best_plan.cost) {
                    best_plan.cost = total_21;
                    best_plan.pages = cost_21.result_pages;
                    best_plan.tuples = cost_21.result_tuples;
                    best_plan.selectivity = sel;
                    best_plan.steps.clear();
                    best_plan.steps.insert(best_plan.steps.end(), plan2.steps.begin(), plan2.steps.end());
                    best_plan.steps.insert(best_plan.steps.end(), plan1.steps.begin(), plan1.steps.end());
                    JoinStep step;
                    step.left_name = buildName(set2);
                    step.right_name = buildName(set1);
                    step.algorithm_name = cost_21.algorithm_name;
                    step.cost = cost_21.cost;
                    step.result_pages = cost_21.result_pages;
                    step.result_tuples = cost_21.result_tuples;
                    step.selectivity = sel;
                    best_plan.steps.push_back(step);
                }
            }

            if (best_plan.cost < std::numeric_limits<double>::max()) {
                dp[mask] = best_plan;
            }
        }
    }

    int full_mask = total_subsets - 1;
    if (dp.find(full_mask) != dp.end()) {
        const DPPlan& final_plan = dp[full_mask];
        result.steps = final_plan.steps;
        result.total_cost = final_plan.cost;
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    return result;
}

std::string SelingerOptimizer::name() const {
    return "Selinger";
}
