#include "selectivity_estimator.h"
#include <algorithm>
#include <cmath>

SelectivityEstimator::SelectivityEstimator(const std::unordered_map<std::string, TableInfo>& tables)
    : tables_(tables) {}

int SelectivityEstimator::getColumnCardinality(const std::string& table, const std::string& column) const {
    auto it = tables_.find(table);
    if (it != tables_.end()) {
        return it->second.join_column_cardinality;
    }
    return 100;
}

double SelectivityEstimator::estimateSelectivity(const std::string& left_table,
                                                 const std::string& right_table,
                                                 const std::vector<JoinCondition>& conditions) const {
    for (const auto& cond : conditions) {
        if ((cond.left_table == left_table && cond.right_table == right_table) ||
            (cond.left_table == right_table && cond.right_table == left_table)) {
            return estimateSelectivity(cond.left_table, cond.left_col,
                                       cond.right_table, cond.right_col);
        }
    }
    return global_selectivity_;
}

double SelectivityEstimator::estimateSelectivity(const std::string& table1, const std::string& col1,
                                                 const std::string& table2, const std::string& col2) const {
    int card1 = getColumnCardinality(table1, col1);
    int card2 = getColumnCardinality(table2, col2);

    int max_card = std::max(card1, card2);
    if (max_card == 0) max_card = 100;
    return 1.0 / static_cast<double>(max_card);
}

int SelectivityEstimator::estimateResultTuples(int tuples_r, int tuples_s, double selectivity) const {
    double expected = static_cast<double>(tuples_r) * static_cast<double>(tuples_s) * selectivity;
    return static_cast<int>(std::ceil(expected));
}

int SelectivityEstimator::estimateResultPages(int pages_r, int pages_s,
                                              int tuples_r, int tuples_s,
                                              double selectivity) const {
    int result_tuples = estimateResultTuples(tuples_r, tuples_s, selectivity);

    double tuples_per_page = 0.0;
    if (pages_r > 0 && tuples_r > 0) {
        tuples_per_page = std::max(tuples_per_page, static_cast<double>(tuples_r) / pages_r);
    }
    if (pages_s > 0 && tuples_s > 0) {
        tuples_per_page = std::max(tuples_per_page, static_cast<double>(tuples_s) / pages_s);
    }
    if (tuples_per_page <= 0) tuples_per_page = 50.0;

    int result_pages = static_cast<int>(std::ceil(
        static_cast<double>(result_tuples) / tuples_per_page));

    return std::max(1, result_pages);
}
