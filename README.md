# SQL Parser Combinator

## Define the grammar or the types for SQL Parser Combinator
1. SELECT
2. FROM
3. WHERE
4. Boolean expressions: AND, OR, and NOT
5. Parenthesis and arithmetic expressions

## Build the SQL Parser Combinator Library
- `Parser<T>` is a callable that receives the full input and a starting character position. 
    - On success it returns `ParseResult<T>`, containing a parsed `value` and `next`, the position immediately after the consumed text. 
    - On failure it returns `std::nullopt`.
- `pMap(parser, function)` transforms a successful result while preserving `next`.
- `pSeq(p1, p2, ...)` runs parsers in order. Each parser starts at the previous parser's `next` position. The result is a tuple of their values.
- `pCombine(function, p1, p2, ...)` sequences parsers and passes their values to a function that builds one result. It is implemented using `pSeq` and `pMap`.
- `pSeq` and `pCombine` move parsed values, so they can be used with AST nodes containing `std::unique_ptr`. A `std::nullopt` result means parsing failed; a successful result's `next` may still be before the end of the input. 

These functions are based off the following blog about parser combinators: https://t3.at/blog/parser-combinators/

## Build the SQL AST