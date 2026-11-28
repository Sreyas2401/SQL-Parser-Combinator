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

    std::cout << "All parser tests passed\n";
}
