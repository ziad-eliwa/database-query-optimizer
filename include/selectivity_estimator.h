#ifndef SELECTIVITY_ESTIMATOR_H
#define SELECTIVITY_ESTIMATOR_H

#include "parser.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <unordered_set>

struct JoinSelectivityResult {
    double selectivity;
    int result_tuples;
    int result_pages;
};

class SelectivityEstimator {
public:
    explicit SelectivityEstimator(const std::unordered_map<std::string, TableInfo>& tables);

    double estimateSelectivity(const std::string& left_table,
                              const std::string& right_table,
                              const std::vector<JoinCondition>& conditions) const;

    double estimateSelectivity(const std::string& table1, const std::string& col1,
                              const std::string& table2, const std::string& col2) const;

    int estimateResultTuples(int tuples_r, int tuples_s, double selectivity) const;

    int estimateResultPages(int pages_r, int pages_s,
                            int tuples_r, int tuples_s,
                            double selectivity) const;

    int getColumnCardinality(const std::string& table, const std::string& column) const;

    void setGlobalSelectivity(double sel) { global_selectivity_ = sel; }

private:
    std::unordered_map<std::string, TableInfo> tables_;
    double global_selectivity_ = 0.01;
};

#endif // SELECTIVITY_ESTIMATOR_H
