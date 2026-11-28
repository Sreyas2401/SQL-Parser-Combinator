#pragma once

#include "parserCombinators.h"
#include "types.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// Each token parser below skips leading whitespace. Its `next` position is
// immediately after the token, before any trailing whitespace.
Parser<std::string> pWhitespace();
Parser<std::string> pKeyword(std::string keyword);
Parser<Identifier> pIdentifier();
Parser<Literal> pNumber();
Parser<Literal> pStringLiteral();
Parser<char> pSymbol(char symbol);
Parser<std::string> pOperator(std::string op);

Parser<ScalarExpression> pScalarExpression();
Parser<PredicateExpression> pPredicateExpression();
Parser<std::vector<SelectItem>> pSelect();
Parser<Identifier> pFrom();
Parser<PredicateExpression> pWhere();
Parser<SelectStatement> pStatement();
std::optional<SelectStatement> parseSql(std::string_view input);
