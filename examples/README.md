# AST example

[`ast_example.cpp`](ast_example.cpp) parses this query and prints its AST:

```sql
SELECT price + tax * 2 FROM orders WHERE price > 20 AND NOT (tax = 0)
```

```text
SelectStatement
  SelectItem
    Add
      Identifier(price)
      Multiply
        Identifier(tax)
        Number(2)
  From
    Identifier(orders)
  Where
    And
      GreaterThan
        Identifier(price)
        Number(20)
      Not
        Equal
          Identifier(tax)
          Number(0)
```

The indentation shows parent and child nodes. `Multiply` is a child of `Add`, reflecting arithmetic precedence. The `Where` branch contains an `And` whose right child is a `Not` expression.

To run the example from the project root:

```sh
cmake -S . -B build
cmake --build build
./build/ast_example
```

This prints the parsed AST. It is separate from the planned relational algebra `EXPLAIN` printer.
