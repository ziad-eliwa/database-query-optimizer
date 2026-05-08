#include "reporter.h"
#include <iostream>
#include <iomanip>
#include <cmath>

void Reporter::printSeparator() {
    std::cout << std::string(65, '-') << std::endl;
}

void Reporter::printOptimizerResult(const std::string& optimizer_name,
                                     const OptimizationResult& result) {
    std::cout << "\n--- " << optimizer_name << " Optimizer ---" << std::endl;

    for (size_t i = 0; i < result.steps.size(); i++) {
        const auto& step = result.steps[i];
        std::cout << "Step " << (i + 1) << ": "
                  << "Join " << step.left_name
                  << " \xe2\x8b\x88 " << step.right_name
                  << "  | Algorithm: " << std::left << std::setw(9) << step.algorithm_name
                  << " | Cost: " << static_cast<int>(step.cost) << " I/Os"
                  << " | Selectivity: " << std::fixed << std::setprecision(4) << step.selectivity
                  << " | Result: " << step.result_pages << " pages, "
                  << step.result_tuples << " tuples"
                  << std::endl;
    }

    std::cout << "Total Cost: " << static_cast<int>(result.total_cost) << " I/Os" << std::endl;
    std::cout << "Time: " << std::fixed << std::setprecision(3) << result.time_ms << "ms" << std::endl;
}

void Reporter::printReport(
    const std::string& query,
    int buffer_size,
    const std::unordered_map<std::string, TableInfo>& tables,
    const std::vector<std::string>& query_tables,
    const OptimizationResult& greedy_result,
    const OptimizationResult& selinger_result)
{
    std::cout << "\nQuery: " << query << std::endl;
    std::cout << "Buffer Pool Size: " << buffer_size << " pages" << std::endl;

    std::cout << "\nTable Statistics:" << std::endl;
    for (const auto& name : query_tables) {
        if (tables.count(name)) {
            const auto& info = tables.at(name);
            std::cout << "  " << info.name << ": " << info.num_pages << " pages, "
                      << info.num_tuples << " tuples" << std::endl;
        }
    }

    printOptimizerResult("Greedy", greedy_result);
    printOptimizerResult("Selinger", selinger_result);

    std::cout << "\n--- Comparison ---" << std::endl;
    std::cout << "Greedy Cost:   " << static_cast<int>(greedy_result.total_cost) << " I/Os" << std::endl;
    std::cout << "Selinger Cost: " << static_cast<int>(selinger_result.total_cost) << " I/Os" << std::endl;

    double greedy_cost = greedy_result.total_cost;
    double selinger_cost = selinger_result.total_cost;

    if (greedy_cost == selinger_cost) {
        std::cout << "Difference:    0% (identical on this input)" << std::endl;
    } else {
        double max_cost = std::max(greedy_cost, selinger_cost);
        double diff_pct = std::abs(greedy_cost - selinger_cost) / max_cost * 100.0;
        std::string better = (selinger_cost < greedy_cost) ? "Selinger" : "Greedy";
        std::cout << "Difference:    " << std::fixed << std::setprecision(1)
                  << diff_pct << "% (" << better << " is cheaper)" << std::endl;
    }

    std::cout << std::endl;
}
