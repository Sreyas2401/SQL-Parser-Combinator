#include "sqlParserCombinator.h"

#include <charconv>
#include <cctype>
#include <system_error>

namespace parserHelpers{

bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

bool isNameStart(char c) {
    const auto ch = static_cast<unsigned char>(c);
    return std::isalpha(ch) != 0 || c == '_';
}

bool isNamePart(char c) {
    const auto ch = static_cast<unsigned char>(c);
    return std::isalnum(ch) != 0 || c == '_';
}

std::size_t skipSpace(std::string_view input, std::size_t pos) {
    while (pos < input.size() && isSpace(input[pos])) ++pos;
    return pos;
}

bool isOperatorChar(char c) {
    return c == '=' || c == '!' || c == '<' || c == '>' ||
           c == '+' || c == '-' || c == '*' || c == '/';
}

} // namespace

Parser<std::string> pWhitespace() {
    return [](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<std::string>> {
        if (pos > input.size()) return std::nullopt;
        auto next = parserHelpers::skipSpace(input, pos);
        return ParseResult<std::string>{std::string(input.substr(pos, next - pos)), next};
    };
}

Parser<std::string> pKeyword(std::string keyword) {
    return [keyword = std::move(keyword)](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<std::string>> {
        if (pos > input.size()) return std::nullopt;
        pos = parserHelpers::skipSpace(input, pos);
        if (keyword.empty() || keyword.size() > input.size() - pos) return std::nullopt;
        for (std::size_t i = 0; i < keyword.size(); ++i) {
            const auto actual = static_cast<unsigned char>(input[pos + i]);
            const auto expected = static_cast<unsigned char>(keyword[i]);
            if (std::tolower(actual) != std::tolower(expected)) return std::nullopt;
        }
        const auto next = pos + keyword.size();
        if (next < input.size() && parserHelpers::isNamePart(input[next])) return std::nullopt;
        return ParseResult<std::string>{std::string(input.substr(pos, keyword.size())), next};
    };
}

Parser<Identifier> pIdentifier() {
    return [](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<Identifier>> {
        if (pos > input.size()) return std::nullopt;
        pos = parserHelpers::skipSpace(input, pos);
        if (pos == input.size() || !parserHelpers::isNameStart(input[pos])) return std::nullopt;
        auto next = pos + 1;
        while (next < input.size() && parserHelpers::isNamePart(input[next])) ++next;
        return ParseResult<Identifier>{Identifier{std::string(input.substr(pos, next - pos))}, next};
    };
}

Parser<Literal> pNumber() {
    return [](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<Literal>> {
        if (pos > input.size()) return std::nullopt;
        pos = parserHelpers::skipSpace(input, pos);
        auto next = pos;
        while (next < input.size() && std::isdigit(static_cast<unsigned char>(input[next]))) ++next;
        if (next == pos) return std::nullopt;

        bool decimal = false;
        if (next < input.size() && input[next] == '.') {
            decimal = true;
            ++next;
            const auto fraction = next;
            while (next < input.size() && std::isdigit(static_cast<unsigned char>(input[next]))) ++next;
            if (next == fraction) return std::nullopt;
        }
        if (next < input.size() && (parserHelpers::isNamePart(input[next]) || input[next] == '.')) return std::nullopt;

        const auto text = input.substr(pos, next - pos);
        if (decimal) {
            try {
                return ParseResult<Literal>{Literal{std::stod(std::string(text))}, next};
            } catch (const std::out_of_range&) {
                return std::nullopt;
            }
        }
        int value = 0;
        const auto converted = std::from_chars(text.data(), text.data() + text.size(), value);
        if (converted.ec != std::errc{} || converted.ptr != text.data() + text.size()) return std::nullopt;
        return ParseResult<Literal>{Literal{value}, next};
    };
}

Parser<Literal> pStringLiteral() {
    return [](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<Literal>> {
        if (pos > input.size()) return std::nullopt;
        pos = parserHelpers::skipSpace(input, pos);
        if (pos == input.size() || input[pos] != '\'') return std::nullopt;
        std::string value;
        for (auto next = pos + 1; next < input.size(); ++next) {
            if (input[next] == '\'') {
                if (next + 1 < input.size() && input[next + 1] == '\'') {
                    value += '\'';
                    ++next;
                } else {
                    return ParseResult<Literal>{Literal{std::move(value)}, next + 1};
                }
            } else {
                value += input[next];
            }
        }
        return std::nullopt;
    };
}

Parser<char> pSymbol(char symbol) {
    return [symbol](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<char>> {
        if (pos > input.size()) return std::nullopt;
        pos = parserHelpers::skipSpace(input, pos);
        if (pos == input.size() || input[pos] != symbol) return std::nullopt;
        return ParseResult<char>{symbol, pos + 1};
    };
}

Parser<std::string> pOperator(std::string op) {
    return [op = std::move(op)](std::string_view input, std::size_t pos)
               -> std::optional<ParseResult<std::string>> {
        if (pos > input.size()) return std::nullopt;
        pos = parserHelpers::skipSpace(input, pos);
        if (op.empty() || op.size() > input.size() - pos || input.substr(pos, op.size()) != op)
            return std::nullopt;
        const auto next = pos + op.size();
        if (next < input.size() && parserHelpers::isOperatorChar(input[next])) return std::nullopt;
        return ParseResult<std::string>{op, next};
    };
}
