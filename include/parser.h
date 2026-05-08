#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <unordered_map>

struct TableInfo {
    std::string name;
    int num_pages;
    int num_tuples;
    int join_column_cardinality;
};

struct JoinCondition {
    std::string left_table;
    std::string left_col;
    std::string right_table;
    std::string right_col;
};

struct ParsedQuery {
    std::vector<std::string> table_names;
    std::vector<JoinCondition> join_conditions;
};

class QueryParser {
public:
    ParsedQuery parse(const std::string& sql) const;

private:
    static std::string trim(const std::string& s);
    static std::string toUpper(const std::string& s);
};

class DataLoader {
public:
    static std::unordered_map<std::string, TableInfo> loadTables(const std::string& filepath);
};

#endif // PARSER_H
