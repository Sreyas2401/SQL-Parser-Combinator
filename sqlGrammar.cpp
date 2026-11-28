#include "sqlParserCombinator.h"

namespace {

using ScalarResult = std::optional<ParseResult<ScalarExpression>>;
using PredicateResult = std::optional<ParseResult<PredicateExpression>>;

ScalarResult scalarAtom(std::string_view input, std::size_t pos);
PredicateResult predicateOr(std::string_view input, std::size_t pos);

ScalarResult scalarAtom(std::string_view input, std::size_t pos) {
    if (auto open = pSymbol('(')(input, pos)) {
        if (auto inner = pScalarExpression()(input, open->next)) {
            if (auto close = pSymbol(')')(input, inner->next))
                return ParseResult<ScalarExpression>{std::move(inner->value), close->next};
        }
    }
    if (auto number = pNumber()(input, pos))
        return ParseResult<ScalarExpression>{ScalarExpression{std::move(number->value)}, number->next};
    if (auto string = pStringLiteral()(input, pos))
        return ParseResult<ScalarExpression>{ScalarExpression{std::move(string->value)}, string->next};
    if (auto name = pIdentifier()(input, pos))
        return ParseResult<ScalarExpression>{ScalarExpression{std::move(name->value)}, name->next};
    return std::nullopt;
}

ScalarResult scalarProduct(std::string_view input, std::size_t pos) {
    auto left = scalarAtom(input, pos);
    if (!left) return std::nullopt;
    while (true) {
        auto op = pOperator("*")(input, left->next);
        ArithmeticOperator kind = ArithmeticOperator::MULTIPLY;
        if (!op) {
            op = pOperator("/")(input, left->next);
            kind = ArithmeticOperator::DIVIDE;
        }
        if (!op) break;
        auto right = scalarAtom(input, op->next);
        if (!right) return std::nullopt;
        auto node = ArithmeticExpression{kind,
            std::make_unique<ScalarExpression>(std::move(left->value)),
            std::make_unique<ScalarExpression>(std::move(right->value))};
        left = ParseResult<ScalarExpression>{ScalarExpression{std::move(node)}, right->next};
    }
    return left;
}

ScalarResult scalarSum(std::string_view input, std::size_t pos) {
    auto left = scalarProduct(input, pos);
    if (!left) return std::nullopt;
    while (true) {
        auto op = pOperator("+")(input, left->next);
        ArithmeticOperator kind = ArithmeticOperator::ADD;
        if (!op) {
            op = pOperator("-")(input, left->next);
            kind = ArithmeticOperator::SUBTRACT;
        }
        if (!op) break;
        auto right = scalarProduct(input, op->next);
        if (!right) return std::nullopt;
        auto node = ArithmeticExpression{kind,
            std::make_unique<ScalarExpression>(std::move(left->value)),
            std::make_unique<ScalarExpression>(std::move(right->value))};
        left = ParseResult<ScalarExpression>{ScalarExpression{std::move(node)}, right->next};
    }
    return left;
}

PredicateResult comparison(std::string_view input, std::size_t pos) {
    auto left = scalarSum(input, pos);
    if (!left) return std::nullopt;
    const struct { const char* text; ComparisonOperator kind; } ops[] = {
        {">=", ComparisonOperator::GREATER_THAN_OR_EQUAL},
        {"<=", ComparisonOperator::LESS_THAN_OR_EQUAL},
        {"!=", ComparisonOperator::NOT_EQUAL},
        {"<>", ComparisonOperator::NOT_EQUAL},
        {"=", ComparisonOperator::EQUAL},
        {">", ComparisonOperator::GREATER_THAN},
        {"<", ComparisonOperator::LESS_THAN}
    };
    for (const auto& op : ops) {
        if (auto matched = pOperator(op.text)(input, left->next)) {
            auto right = scalarSum(input, matched->next);
            if (!right) return std::nullopt;
            return ParseResult<PredicateExpression>{
                PredicateExpression{ComparisonExpression{
                    op.kind, std::move(left->value), std::move(right->value)}},
                right->next};
        }
    }
    return std::nullopt;
}

PredicateResult predicateAtom(std::string_view input, std::size_t pos) {
    if (auto open = pSymbol('(')(input, pos)) {
        if (auto inner = predicateOr(input, open->next)) {
            if (auto close = pSymbol(')')(input, inner->next))
                return ParseResult<PredicateExpression>{std::move(inner->value), close->next};
        }
    }
    if (auto value = pKeyword("TRUE")(input, pos))
        return ParseResult<PredicateExpression>{PredicateExpression{true}, value->next};
    if (auto value = pKeyword("FALSE")(input, pos))
        return ParseResult<PredicateExpression>{PredicateExpression{false}, value->next};
    return comparison(input, pos);
}

PredicateResult predicateNot(std::string_view input, std::size_t pos) {
    if (auto keyword = pKeyword("NOT")(input, pos)) {
        auto operand = predicateNot(input, keyword->next);
        if (!operand) return std::nullopt;
        auto node = NotExpression{
            std::make_unique<PredicateExpression>(std::move(operand->value))};
        return ParseResult<PredicateExpression>{PredicateExpression{std::move(node)}, operand->next};
    }
    return predicateAtom(input, pos);
}

PredicateResult predicateAnd(std::string_view input, std::size_t pos) {
    auto left = predicateNot(input, pos);
    if (!left) return std::nullopt;
    while (auto op = pKeyword("AND")(input, left->next)) {
        auto right = predicateNot(input, op->next);
        if (!right) return std::nullopt;
        auto node = BooleanExpression{BooleanOperator::AND,
            std::make_unique<PredicateExpression>(std::move(left->value)),
            std::make_unique<PredicateExpression>(std::move(right->value))};
        left = ParseResult<PredicateExpression>{PredicateExpression{std::move(node)}, right->next};
    }
    return left;
}

PredicateResult predicateOr(std::string_view input, std::size_t pos) {
    auto left = predicateAnd(input, pos);
    if (!left) return std::nullopt;
    while (auto op = pKeyword("OR")(input, left->next)) {
        auto right = predicateAnd(input, op->next);
        if (!right) return std::nullopt;
        auto node = BooleanExpression{BooleanOperator::OR,
            std::make_unique<PredicateExpression>(std::move(left->value)),
            std::make_unique<PredicateExpression>(std::move(right->value))};
        left = ParseResult<PredicateExpression>{PredicateExpression{std::move(node)}, right->next};
    }
    return left;
}

} // namespace

Parser<ScalarExpression> pScalarExpression() {
    return [](std::string_view input, std::size_t pos) { return scalarSum(input, pos); };
}

Parser<PredicateExpression> pPredicateExpression() {
    return [](std::string_view input, std::size_t pos) { return predicateOr(input, pos); };
}

Parser<std::vector<SelectItem>> pSelect() {
    return [](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<std::vector<SelectItem>>> {
        auto keyword = pKeyword("SELECT")(input, pos);
        if (!keyword) return std::nullopt;
        std::vector<SelectItem> items;
        if (auto star = pSymbol('*')(input, keyword->next)) {
            items.push_back(SelectItem{Wildcard{}});
            return ParseResult<std::vector<SelectItem>>{std::move(items), star->next};
        }
        auto expression = pScalarExpression()(input, keyword->next);
        if (!expression) return std::nullopt;
        items.push_back(SelectItem{std::move(expression->value)});
        return ParseResult<std::vector<SelectItem>>{std::move(items), expression->next};
    };
}

Parser<Identifier> pFrom() {
    return pCombine([](std::string, Identifier table) { return table; },
                    pKeyword("FROM"), pIdentifier());
}

Parser<PredicateExpression> pWhere() {
    return pCombine([](std::string, PredicateExpression predicate) {
                        return predicate;
                    }, pKeyword("WHERE"), pPredicateExpression());
}

Parser<SelectStatement> pStatement() {
    auto required = pSeq(pSelect(), pFrom());
    return [required = std::move(required)](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<SelectStatement>> {
        auto clauses = required(input, pos);
        if (!clauses) return std::nullopt;
        SelectStatement statement{};
        statement.selectItems = std::move(std::get<0>(clauses->value));
        statement.fromTable = std::move(std::get<1>(clauses->value));
        auto next = clauses->next;
        if (pKeyword("WHERE")(input, next)) {
            auto where = pWhere()(input, next);
            if (!where) return std::nullopt;
            statement.whereClause = std::move(where->value);
            next = where->next;
        }
        return ParseResult<SelectStatement>{std::move(statement), next};
    };
}

std::optional<SelectStatement> parseSql(std::string_view input) {
    auto parsed = pStatement()(input, 0);
    if (!parsed) return std::nullopt;
    auto next = pWhitespace()(input, parsed->next)->next;
    if (next < input.size() && input[next] == ';') next = pWhitespace()(input, next + 1)->next;
    if (next != input.size()) return std::nullopt;
    return std::move(parsed->value);
}
