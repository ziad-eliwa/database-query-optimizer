#include "parser.h"
#include "buffer_pool.h"
#include "cost_estimator.h"
#include "optimizer.h"
#include "reporter.h"
#include "selectivity_estimator.h"

#include <iostream>
#include <string>
#include <memory>
#include <vector>
#include <filesystem>

namespace {
    std::string resolveDefaultDataPath(const char *argv0) {
        namespace fs = std::filesystem;
        std::vector<fs::path> candidates;

        if (argv0 && argv0[0] != '\0') {
            fs::path exe_path = fs::absolute(argv0);
            fs::path exe_dir = exe_path.parent_path();
            candidates.push_back(exe_dir / ".." / "data" / "tables.txt");
            candidates.push_back(exe_dir / "data" / "tables.txt");
        }

        candidates.push_back(fs::path("../data") / "tables.txt");
        candidates.push_back(fs::path("data") / "tables.txt");

        for (const auto &path : candidates) {
            std::error_code ec;
            if (fs::exists(path, ec)) {
                return path.string();
            }
        }

        return "data/tables.txt";
    }
}

void printUsage(const char *program_name) {
    std::cerr << "Usage: " << program_name
              << " --query \"SQL_QUERY\" [--buffer SIZE] [--data PATH]" << std::endl;
    std::cerr << std::endl;
    std::cerr << "Options:" << std::endl;
    std::cerr << "  --query   SQL query string (required)" << std::endl;
    std::cerr << "  --buffer  Buffer pool size in pages (default: 3)" << std::endl;
    std::cerr << "  --data    Path to table metadata file (default: data/tables.txt)" << std::endl;
    std::cerr << std::endl;
    std::cerr << "Example:" << std::endl;
    std::cerr << "  " << program_name
              << " --query \"SELECT * FROM A, B, C WHERE A.id = B.id AND B.id = C.id\"" << std::endl;
}

int main(int argc, char *argv[]) {
    std::string query_str;
    int buffer_size = 3;
    std::string data_path = resolveDefaultDataPath(argv[0]);

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--query" && i + 1 < argc) {
            query_str = argv[++i];
        }
        else if (arg == "--buffer" && i + 1 < argc) {
            buffer_size = std::stoi(argv[++i]);
        }
        else if (arg == "--data" && i + 1 < argc) {
            data_path = argv[++i];
        }
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        }
    }

    if (query_str.empty()) {
        std::cerr << "Error: --query argument is required." << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    std::unordered_map<std::string, TableInfo> all_tables;
    try {
        all_tables = DataLoader::loadTables(data_path);
    }
    catch (const std::exception &e) {
        std::cerr << "Error loading tables: " << e.what() << std::endl;
        return 1;
    }

    QueryParser parser;
    ParsedQuery parsed;
    try {
        parsed = parser.parse(query_str);
    }
    catch (const std::exception &e) {
        std::cerr << "Error parsing query: " << e.what() << std::endl;
        return 1;
    }

    for (const auto &tname : parsed.table_names) {
        if (all_tables.find(tname) == all_tables.end()) {
            std::cerr << "Error: table '" << tname << "' not found in " << data_path << std::endl;
            return 1;
        }
    }

    BufferPool buffer_pool(buffer_size);
    CostEstimator estimator(buffer_size);
    SelectivityEstimator selectivity_estimator(all_tables);
    estimator.setSelectivityEstimator(&selectivity_estimator);

    GreedyOptimizer greedy;
    OptimizationResult greedy_result = greedy.optimize(
        all_tables, parsed.table_names, parsed.join_conditions,
        estimator, selectivity_estimator);

    SelingerOptimizer selinger;
    OptimizationResult selinger_result = selinger.optimize(
        all_tables, parsed.table_names, parsed.join_conditions,
        estimator, selectivity_estimator);

    Reporter::printReport(
        query_str, buffer_size, all_tables,
        parsed.table_names, greedy_result, selinger_result);

    return 0;
}
