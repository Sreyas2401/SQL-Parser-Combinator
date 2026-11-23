#pragma once

#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

enum class ArithmeticOperator {
    ADD,
    SUBTRACT,
    MULTIPLY,
    DIVIDE
};

enum class BooleanOperator {
    AND,
    OR
};

enum class ComparisonOperator {
    EQUAL,
    NOT_EQUAL,
    LESS_THAN,
    LESS_THAN_OR_EQUAL,
    GREATER_THAN,
    GREATER_THAN_OR_EQUAL
};

struct Identifier {
    std::string name;
};

struct Literal {
    std::variant<int, double, std::string> value;
};

struct ScalarExpression;
struct ArithmeticExpression {
    ArithmeticOperator op;
    std::unique_ptr<ScalarExpression> left;
    std::unique_ptr<ScalarExpression> right;
};

struct ScalarExpression {
    std::variant<Identifier, Literal, ArithmeticExpression> value;
};

struct ComparisonExpression {
    ComparisonOperator op;
    ScalarExpression left;
    ScalarExpression right;
};

struct PredicateExpression;

struct BooleanExpression {
    BooleanOperator op;
    std::unique_ptr<PredicateExpression> left;
    std::unique_ptr<PredicateExpression> right;
};

struct NotExpression {
    std::unique_ptr<PredicateExpression> operand;
};

struct PredicateExpression {
    std::variant<bool, ComparisonExpression, BooleanExpression, NotExpression> value;
};

struct Wildcard {};

struct SelectItem {
    std::variant<Wildcard, ScalarExpression> value;
};

struct SelectStatement {
    std::vector<SelectItem> selectItems;
    Identifier fromTable;
    std::optional<PredicateExpression> whereClause;
};

