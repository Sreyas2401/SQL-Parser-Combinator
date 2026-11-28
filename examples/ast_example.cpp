#include "sqlParserCombinator.h"

#include <iostream>
#include <string_view>
#include <type_traits>
#include <variant>

namespace {

void line(int depth, std::string_view label) {
    for (int i = 0; i < depth; ++i) std::cout << "  ";
    std::cout << label << '\n';
}

std::string_view arithmeticName(ArithmeticOperator op) {
    switch (op) {
        case ArithmeticOperator::ADD: return "Add";
        case ArithmeticOperator::SUBTRACT: return "Subtract";
        case ArithmeticOperator::MULTIPLY: return "Multiply";
        case ArithmeticOperator::DIVIDE: return "Divide";
    }
    return "Unknown arithmetic operator";
}

std::string_view comparisonName(ComparisonOperator op) {
    switch (op) {
        case ComparisonOperator::EQUAL: return "Equal";
        case ComparisonOperator::NOT_EQUAL: return "NotEqual";
        case ComparisonOperator::LESS_THAN: return "LessThan";
        case ComparisonOperator::LESS_THAN_OR_EQUAL: return "LessThanOrEqual";
        case ComparisonOperator::GREATER_THAN: return "GreaterThan";
        case ComparisonOperator::GREATER_THAN_OR_EQUAL: return "GreaterThanOrEqual";
    }
    return "Unknown comparison operator";
}

void printScalar(const ScalarExpression& expression, int depth);
void printPredicate(const PredicateExpression& expression, int depth);

void printScalar(const ScalarExpression& expression, int depth) {
    std::visit([depth](const auto& value) {
        using Node = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<Node, Identifier>) {
            line(depth, "Identifier(" + value.name + ")");
        } else if constexpr (std::is_same_v<Node, Literal>) {
            std::visit([depth](const auto& literal) {
                using Value = std::decay_t<decltype(literal)>;
                if constexpr (std::is_same_v<Value, std::string>)
                    line(depth, "String('" + literal + "')");
                else
                    line(depth, "Number(" + std::to_string(literal) + ")");
            }, value.value);
        } else {
            line(depth, arithmeticName(value.op));
            printScalar(*value.left, depth + 1);
            printScalar(*value.right, depth + 1);
        }
    }, expression.value);
}

void printPredicate(const PredicateExpression& expression, int depth) {
    std::visit([depth](const auto& value) {
        using Node = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<Node, bool>) {
            line(depth, value ? "True" : "False");
        } else if constexpr (std::is_same_v<Node, ComparisonExpression>) {
            line(depth, comparisonName(value.op));
            printScalar(value.left, depth + 1);
            printScalar(value.right, depth + 1);
        } else if constexpr (std::is_same_v<Node, BooleanExpression>) {
            line(depth, value.op == BooleanOperator::AND ? "And" : "Or");
            printPredicate(*value.left, depth + 1);
            printPredicate(*value.right, depth + 1);
        } else {
            line(depth, "Not");
            printPredicate(*value.operand, depth + 1);
        }
    }, expression.value);
}

void printStatement(const SelectStatement& statement) {
    line(0, "SelectStatement");
    for (const auto& item : statement.selectItems) {
        line(1, "SelectItem");
        if (std::holds_alternative<Wildcard>(item.value))
            line(2, "Wildcard(*)");
        else
            printScalar(std::get<ScalarExpression>(item.value), 2);
    }
    line(1, "From");
    line(2, "Identifier(" + statement.fromTable.name + ")");
    if (statement.whereClause) {
        line(1, "Where");
        printPredicate(*statement.whereClause, 2);
    }
}

} // namespace

int main() {
    constexpr std::string_view sql =
        "SELECT price + tax * 2 FROM orders WHERE price > 20 AND NOT (tax = 0)";
    auto statement = parseSql(sql);
    if (!statement) {
        std::cerr << "Could not parse example query\n";
        return 1;
    }

    std::cout << sql << "\n\n";
    printStatement(*statement);
}
