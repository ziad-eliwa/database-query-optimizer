#ifndef REPORTER_H
#define REPORTER_H

#include "parser.h"
#include "optimizer.h"
#include <string>
#include <unordered_map>

class Reporter {
public:
    static void printReport(
        const std::string& query,
        int buffer_size,
        const std::unordered_map<std::string, TableInfo>& tables,
        const std::vector<std::string>& query_tables,
        const OptimizationResult& greedy_result,
        const OptimizationResult& selinger_result
    );

private:
    static void printSeparator();
    static void printOptimizerResult(
        const std::string& optimizer_name,
        const OptimizationResult& result
    );
};

#endif // REPORTER_H
