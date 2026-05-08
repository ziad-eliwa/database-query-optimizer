#include "optimizer.h"
#include <chrono>
#include <algorithm>
#include <limits>
#include <cmath>
#include <set>

static bool canJoin(const std::set<std::string>& left_tables,
                    const std::string& right_table,
                    const std::vector<JoinCondition>& conditions) {
    for (const auto& cond : conditions) {
        if ((left_tables.count(cond.left_table) && right_table == cond.right_table) ||
            (left_tables.count(cond.right_table) && right_table == cond.left_table)) {
            return true;
        }
    }
    return false;
}

static std::pair<double, double> getSelectivityForJoin(
        const std::string& left_name,
        const std::string& right_name,
        const std::vector<JoinCondition>& conditions,
        const SelectivityEstimator& selectivity_estimator) {
    for (const auto& cond : conditions) {
        if ((cond.left_table == left_name && cond.right_table == right_name) ||
            (cond.left_table == right_name && cond.right_table == left_name)) {
            double sel = selectivity_estimator.estimateSelectivity(cond.left_table, cond.left_col,
                                                                   cond.right_table, cond.right_col);
            return {sel, sel};
        }
    }
    for (const auto& cond : conditions) {
        if (cond.left_table == left_name || cond.left_table == right_name ||
            cond.right_table == left_name || cond.right_table == right_name) {
            double sel = selectivity_estimator.estimateSelectivity(cond.left_table, cond.left_col,
                                                                   cond.right_table, cond.right_col);
            return {sel, sel};
        }
    }
    return {0.01, 0.01};
}

OptimizationResult GreedyOptimizer::optimize(
    const std::unordered_map<std::string, TableInfo>& tables,
    const std::vector<std::string>& query_tables,
    const std::vector<JoinCondition>& conditions,
    const CostEstimator& estimator,
    const SelectivityEstimator& selectivity_estimator)
{
    auto start_time = std::chrono::high_resolution_clock::now();

    OptimizationResult result;
    result.total_cost = 0;

    if (query_tables.size() < 2) {
        auto end_time = std::chrono::high_resolution_clock::now();
        result.time_ms = std::chrono::duration<double, std::milli>(
            end_time - start_time).count();
        return result;
    }

    std::vector<std::string> remaining(query_tables.begin(), query_tables.end());
    std::set<std::string> joined_tables;
    std::string current_name;
    int current_pages = 0;
    int current_tuples = 0;
    double current_selectivity = 1.0;

    double best_cost = std::numeric_limits<double>::max();
    int best_i = -1, best_j = -1;
    std::string best_algo;

    for (size_t i = 0; i < remaining.size(); i++) {
        for (size_t j = i + 1; j < remaining.size(); j++) {
            std::set<std::string> left_set = {remaining[i]};
            if (!canJoin(left_set, remaining[j], conditions)) continue;

            int pi = tables.at(remaining[i]).num_pages;
            int pj = tables.at(remaining[j]).num_pages;
            int ti = tables.at(remaining[i]).num_tuples;
            int tj = tables.at(remaining[j]).num_tuples;

            auto sel_pair = getSelectivityForJoin(remaining[i], remaining[j], conditions, selectivity_estimator);
            double sel = sel_pair.first;

            auto c_ij = estimator.estimateJoinCost(pi, pj, ti, tj, sel, remaining[i], remaining[j], conditions);
            auto c_ji = estimator.estimateJoinCost(pj, pi, tj, ti, sel, remaining[j], remaining[i], conditions);

            bool prefer_ij = (c_ij.cost < c_ji.cost) || (c_ij.cost == c_ji.cost && pi <= pj);
            if (prefer_ij && c_ij.cost < best_cost) {
                best_cost = c_ij.cost;
                best_i = static_cast<int>(i);
                best_j = static_cast<int>(j);
                best_algo = c_ij.algorithm_name;
            }
            if (!prefer_ij && c_ji.cost < best_cost) {
                best_cost = c_ji.cost;
                best_i = static_cast<int>(j);
                best_j = static_cast<int>(i);
                best_algo = c_ji.algorithm_name;
            }
        }
    }

    int pages_l = tables.at(remaining[best_i]).num_pages;
    int pages_r = tables.at(remaining[best_j]).num_pages;
    int tuples_l = tables.at(remaining[best_i]).num_tuples;
    int tuples_r = tables.at(remaining[best_j]).num_tuples;

    auto sel_pair1 = getSelectivityForJoin(remaining[best_i], remaining[best_j], conditions, selectivity_estimator);
    double sel1 = sel_pair1.first;

    auto step1_result = estimator.estimateJoinCost(pages_l, pages_r, tuples_l, tuples_r, sel1,
                                                   remaining[best_i], remaining[best_j], conditions);

    JoinStep step1;
    step1.left_name = remaining[best_i];
    step1.right_name = remaining[best_j];
    step1.algorithm_name = step1_result.algorithm_name;
    step1.cost = step1_result.cost;
    step1.result_pages = step1_result.result_pages;
    step1.result_tuples = step1_result.result_tuples;
    step1.selectivity = sel1;
    result.steps.push_back(step1);
    result.total_cost += step1_result.cost;

    current_name = remaining[best_i] + remaining[best_j];
    current_pages = step1_result.result_pages;
    current_tuples = step1_result.result_tuples;
    current_selectivity = sel1;
    joined_tables.insert(remaining[best_i]);
    joined_tables.insert(remaining[best_j]);

    int rm1 = std::max(best_i, best_j);
    int rm2 = std::min(best_i, best_j);
    remaining.erase(remaining.begin() + rm1);
    remaining.erase(remaining.begin() + rm2);

    while (!remaining.empty()) {
        double best_sc = std::numeric_limits<double>::max();
        int best_idx = -1;
        std::string best_sa;
        bool swap_order = false;

        for (size_t i = 0; i < remaining.size(); i++) {
            if (!canJoin(joined_tables, remaining[i], conditions)) continue;

            int pt = tables.at(remaining[i]).num_pages;
            int tt = tables.at(remaining[i]).num_tuples;

            auto sel_pair2 = getSelectivityForJoin(current_name, remaining[i], conditions, selectivity_estimator);
            double sel2 = sel_pair2.first;

            auto c_inter = estimator.estimateJoinCost(current_pages, pt, current_tuples, tt, sel2,
                                                      current_name, remaining[i], conditions);
            auto c_outer = estimator.estimateJoinCost(pt, current_pages, tt, current_tuples, sel2,
                                                      remaining[i], current_name, conditions);

            bool prefer_inter_first = (c_inter.cost <= c_outer.cost);
            if (c_inter.cost == c_outer.cost) {
                prefer_inter_first = (current_pages <= pt);
            }
            best_sc = prefer_inter_first ? c_inter.cost : c_outer.cost;
            best_idx = static_cast<int>(i);
            best_sa = prefer_inter_first ? c_inter.algorithm_name : c_outer.algorithm_name;
            swap_order = !prefer_inter_first;
        }

        if (best_idx == -1) {
            best_idx = 0;
            int pt = tables.at(remaining[0]).num_pages;
            int tt = tables.at(remaining[0]).num_tuples;
            auto c1 = estimator.estimateJoinCost(current_pages, pt, current_tuples, tt, 0.01,
                                                 current_name, remaining[0], conditions);
            best_sc = c1.cost;
            best_sa = c1.algorithm_name;
            swap_order = false;
        }

        int pn = tables.at(remaining[best_idx]).num_pages;
        int tn = tables.at(remaining[best_idx]).num_tuples;

        auto sel_pair3 = getSelectivityForJoin(current_name, remaining[best_idx], conditions, selectivity_estimator);
        double sel3 = sel_pair3.first;

        auto step_result = estimator.estimateJoinCost(current_pages, pn, current_tuples, tn, sel3,
                                                      current_name, remaining[best_idx], conditions);

        JoinStep step;
        if (swap_order) {
            step.left_name = remaining[best_idx];
            step.right_name = current_name;
        } else {
            step.left_name = current_name;
            step.right_name = remaining[best_idx];
        }
        step.algorithm_name = step_result.algorithm_name;
        step.cost = step_result.cost;
        step.result_pages = step_result.result_pages;
        step.result_tuples = step_result.result_tuples;
        step.selectivity = sel3;
        result.steps.push_back(step);
        result.total_cost += step_result.cost;

        current_name = current_name + remaining[best_idx];
        current_pages = step_result.result_pages;
        current_tuples = step_result.result_tuples;
        current_selectivity = sel3;
        joined_tables.insert(remaining[best_idx]);
        remaining.erase(remaining.begin() + best_idx);
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    result.time_ms = std::chrono::duration<double, std::milli>(
        end_time - start_time).count();

    return result;
}

std::string GreedyOptimizer::name() const {
    return "Greedy";
}
