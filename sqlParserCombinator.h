#pragma once

#include "types.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

template <typename T>
struct ParseResult {
    T value;
    std::size_t next;
};

// A parser reads from `input` at `position` and returns its value and the
// position immediately after the text it consumed. nullopt means failure.
template <typename T>
using Parser = std::function<std::optional<ParseResult<T>>(
    std::string_view input, std::size_t position)>;

// Each token parser below skips leading whitespace. Its `next` position is
// immediately after the token, before any trailing whitespace.
Parser<std::string> pWhitespace();
Parser<std::string> pKeyword(std::string keyword);
Parser<Identifier> pIdentifier();
Parser<Literal> pNumber();
Parser<Literal> pStringLiteral();
Parser<char> pSymbol(char symbol);
Parser<std::string> pOperator(std::string op);

template <typename T>
Parser<std::tuple<T>> pSeq(Parser<T> parser) {
    return [parser = std::move(parser)](std::string_view input,
                                        std::size_t position)
               -> std::optional<ParseResult<std::tuple<T>>> {
        auto result = parser(input, position);
        if (!result) return std::nullopt;
        return ParseResult<std::tuple<T>>{
            std::tuple<T>{std::move(result->value)}, result->next};
    };
}

template <typename T, typename U, typename... Rest>
Parser<std::tuple<T, U, Rest...>> pSeq(Parser<T> first,
                                      Parser<U> second,
                                      Parser<Rest>... rest) {
    auto tail = pSeq(std::move(second), std::move(rest)...);
    return [first = std::move(first), tail = std::move(tail)](
               std::string_view input, std::size_t position)
               -> std::optional<ParseResult<std::tuple<T, U, Rest...>>> {
        auto head = first(input, position);
        if (!head) return std::nullopt;

        auto remaining = tail(input, head->next);
        if (!remaining) return std::nullopt;

        return ParseResult<std::tuple<T, U, Rest...>>{
            std::tuple_cat(std::tuple<T>{std::move(head->value)},
                           std::move(remaining->value)),
            remaining->next};
    };
}

// Transform a successful parser's value without changing how much it consumed.
template <typename T, typename Mapper>
auto pMap(Parser<T> parser, Mapper map)
    -> Parser<std::invoke_result_t<Mapper&, T>> {
    using Result = std::invoke_result_t<Mapper&, T>;
    return [parser = std::move(parser), map = std::move(map)](
               std::string_view input, std::size_t position)
               -> std::optional<ParseResult<Result>> {
        auto parsed = parser(input, position);
        if (!parsed) return std::nullopt;

        return ParseResult<Result>{
            std::invoke(map, std::move(parsed->value)), parsed->next};
    };
}

// Sequence parsers, then build one value from their results. The builder
// receives each parsed value by move, so AST nodes can contain unique_ptr.
template <typename Builder, typename T, typename... Rest>
auto pCombine(Builder build, Parser<T> first, Parser<Rest>... rest)
    -> Parser<std::invoke_result_t<Builder&, T, Rest...>> {
    auto sequence = pSeq(std::move(first), std::move(rest)...);
    return pMap(std::move(sequence),
                [build = std::move(build)](std::tuple<T, Rest...> values) {
                    return std::apply(build, std::move(values));
                });
}
