#include "parser.h"
#include <sstream>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

std::string QueryParser::trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

std::string QueryParser::toUpper(const std::string& s) {
    std::string result = s;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
}

ParsedQuery QueryParser::parse(const std::string& sql) const {
    ParsedQuery result;
    std::string upper_sql = toUpper(sql);

    size_t from_pos = upper_sql.find("FROM");
    if (from_pos == std::string::npos) {
        throw std::runtime_error("Parser error: missing FROM clause");
    }

    size_t where_pos = upper_sql.find("WHERE");
    size_t from_start = from_pos + 4;
    size_t from_end = (where_pos != std::string::npos) ? where_pos : sql.size();

    std::string from_clause = trim(sql.substr(from_start, from_end - from_start));

    std::stringstream from_stream(from_clause);
    std::string table_token;
    while (std::getline(from_stream, table_token, ',')) {
        std::string t = trim(table_token);
        if (!t.empty()) {
            result.table_names.push_back(t);
        }
    }

    if (where_pos != std::string::npos) {
        size_t where_start = where_pos + 5;
        std::string where_clause = trim(sql.substr(where_start));

        std::string upper_where = toUpper(where_clause);
        std::vector<std::string> conditions;
        size_t pos = 0;
        while (pos < where_clause.size()) {
            size_t and_pos = upper_where.find("AND", pos);
            if (and_pos == std::string::npos) {
                conditions.push_back(trim(where_clause.substr(pos)));
                break;
            } else {
                conditions.push_back(trim(where_clause.substr(pos, and_pos - pos)));
                pos = and_pos + 3;
            }
        }

        for (const auto& cond : conditions) {
            if (cond.empty()) continue;

            size_t eq_pos = cond.find('=');
            if (eq_pos == std::string::npos) continue;

            std::string left_part = trim(cond.substr(0, eq_pos));
            std::string right_part = trim(cond.substr(eq_pos + 1));

            size_t left_dot = left_part.find('.');
            size_t right_dot = right_part.find('.');

            if (left_dot != std::string::npos && right_dot != std::string::npos) {
                JoinCondition jc;
                jc.left_table = trim(left_part.substr(0, left_dot));
                jc.left_col = trim(left_part.substr(left_dot + 1));
                jc.right_table = trim(right_part.substr(0, right_dot));
                jc.right_col = trim(right_part.substr(right_dot + 1));
                result.join_conditions.push_back(jc);
            }
        }
    }

    return result;
}

std::unordered_map<std::string, TableInfo> DataLoader::loadTables(const std::string& filepath) {
    std::unordered_map<std::string, TableInfo> tables;
    std::ifstream file(filepath);

    if (!file.is_open()) {
        throw std::runtime_error("DataLoader error: cannot open file '" + filepath + "'");
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = line;
        size_t start = trimmed.find_first_not_of(" \t");
        if (start == std::string::npos || trimmed[start] == '#') continue;

        std::istringstream iss(line);
        TableInfo info;
        if (iss >> info.name >> info.num_pages >> info.num_tuples >> info.join_column_cardinality) {
            tables[info.name] = info;
        } else if (iss >> info.name >> info.num_pages >> info.num_tuples) {
            info.join_column_cardinality = info.num_tuples / 10;
            tables[info.name] = info;
        }
    }

    return tables;
}
