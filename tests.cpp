#include "sqlParserCombinator.h"

#include <cassert>
#include <iostream>
#include <string_view>
#include <tuple>
#include <variant>

int main() {
    {
        auto spaces = pWhitespace()(" \t\nname", 0);
        assert(spaces && spaces->value == " \t\n" && spaces->next == 3);
        assert(pWhitespace()("name", 0)->next == 0);
    }
    {
        auto keyword = pKeyword("SELECT");
        auto result = keyword("  select name", 0);
        assert(result && result->value == "select" && result->next == 8);
        assert(!keyword("SELECTED name", 0));
        assert(!keyword("sel", 0));
    }
    {
        auto identifier = pIdentifier();
        auto result = identifier("  user_2,", 0);
        assert(result && result->value.name == "user_2" && result->next == 8);
        assert(!identifier("  2user", 0));
    }
    {
        auto integer = pNumber()("  20 ", 0);
        assert(integer && std::get<int>(integer->value.value) == 20 && integer->next == 4);
        auto decimal = pNumber()("3.25)", 0);
        assert(decimal && std::get<double>(decimal->value.value) == 3.25 && decimal->next == 4);
        assert(!pNumber()("12abc", 0));
        assert(!pNumber()("1.", 0));
        assert(!pNumber()("999999999999999999999999", 0));
    }
    {
        auto quoted = pStringLiteral()("'O''Brien' FROM", 0);
        assert(quoted && std::get<std::string>(quoted->value.value) == "O'Brien");
        assert(quoted->next == 10);
        assert(!pStringLiteral()("'unfinished", 0));
    }
    {
        auto symbol = pSymbol(',')("  , name", 0);
        assert(symbol && symbol->value == ',' && symbol->next == 3);
        assert(!pSymbol(',')("  )", 0));
        auto greater = pOperator(">")(" >= 20", 0);
        assert(!greater);
        auto greaterEqual = pOperator(">=")(" >= 20", 0);
        assert(greaterEqual && greaterEqual->next == 3);
    }
    {
        auto parser = pSeq(pKeyword("SELECT"), pIdentifier(),
                           pKeyword("FROM"), pIdentifier());
        constexpr std::string_view sql = "SELECT name FROM users";
        auto result = parser(sql, 0);
        assert(result && result->next == sql.size());
        assert(std::get<1>(result->value).name == "name");
        assert(std::get<3>(result->value).name == "users");
        assert(!parser("SELECT name WHERE users", 0));

        auto name = pMap(pIdentifier(), [](Identifier id) { return id.name; });
        auto mapped = name("  age", 0);
        assert(mapped && mapped->value == "age" && mapped->next == 5);

        auto combined = pCombine(
            [](std::string, Identifier column, std::string, Identifier table) {
                return column.name + "@" + table.name;
            }, pKeyword("SELECT"), pIdentifier(), pKeyword("FROM"), pIdentifier());
        auto built = combined(sql, 0);
        assert(built && built->value == "name@users" && built->next == sql.size());
    }
    {
        auto query = parseSql("SELECT name FROM users WHERE age > 20");
        assert(query && query->fromTable.name == "users");
        assert(query->selectItems.size() == 1);
        auto& selected = std::get<ScalarExpression>(query->selectItems[0].value);
        assert(std::get<Identifier>(selected.value).name == "name");
        auto& comparison = std::get<ComparisonExpression>(query->whereClause->value);
        assert(comparison.op == ComparisonOperator::GREATER_THAN);
        assert(std::get<Identifier>(comparison.left.value).name == "age");
        assert(std::get<int>(std::get<Literal>(comparison.right.value).value) == 20);

        auto wildcard = parseSql(" select * from users ; ");
        assert(wildcard && !wildcard->whereClause);
        assert(std::holds_alternative<Wildcard>(wildcard->selectItems[0].value));
    }
    {
        auto query = parseSql("SELECT a + b * 2 FROM t WHERE a = 1 OR b = 2 AND NOT c = 3");
        assert(query);
        auto& projection = std::get<ScalarExpression>(query->selectItems[0].value);
        auto& sum = std::get<ArithmeticExpression>(projection.value);
        assert(sum.op == ArithmeticOperator::ADD);
        assert(std::get<ArithmeticExpression>(sum.right->value).op == ArithmeticOperator::MULTIPLY);
        auto& predicate = std::get<BooleanExpression>(query->whereClause->value);
        assert(predicate.op == BooleanOperator::OR);
        auto& conjunction = std::get<BooleanExpression>(predicate.right->value);
        assert(conjunction.op == BooleanOperator::AND);
        assert(std::holds_alternative<NotExpression>(conjunction.right->value));

        auto grouped = parseSql("SELECT (a + b) * 2 FROM t WHERE (a = 1 OR b = 2) AND c = 3");
        assert(grouped);
        auto& groupedProduct = std::get<ArithmeticExpression>(
            std::get<ScalarExpression>(grouped->selectItems[0].value).value);
        assert(groupedProduct.op == ArithmeticOperator::MULTIPLY);
        assert(std::get<ArithmeticExpression>(groupedProduct.left->value).op == ArithmeticOperator::ADD);
        auto& groupedAnd = std::get<BooleanExpression>(grouped->whereClause->value);
        assert(groupedAnd.op == BooleanOperator::AND);
        assert(std::get<BooleanExpression>(groupedAnd.left->value).op == BooleanOperator::OR);

        auto groupedComparison = parseSql("SELECT a FROM t WHERE (a + 1) > 20");
        assert(groupedComparison);
        auto& comparison = std::get<ComparisonExpression>(groupedComparison->whereClause->value);
        assert(std::get<ArithmeticExpression>(comparison.left.value).op == ArithmeticOperator::ADD);
    }
    {
        assert(!parseSql("SELECT name FROM users WHERE age >"));
        assert(!parseSql("SELECT name FROM users trailing"));
        assert(!parseSql("SELECT name FROM users WHERE age > 20 garbage"));
        assert(!parseSql("SELECT name users"));
    }

    std::cout << "All parser tests passed\n";
}
