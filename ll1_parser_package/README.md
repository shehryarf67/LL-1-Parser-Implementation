# LL(1) Parser Design and Implementation (C++)

This package is a **fully working guide implementation** for the CS4031 Compiler Construction Assignment 02. It follows the required modular C++ structure and includes sample grammars, sample input files, a build script, and generated outputs.

## Team information
Replace this section with your real details before submission.
- Student 1: Your Name (Roll Number)
- Student 2: Your Name (Roll Number)
- Section: A

## Language used
C++17

## Project structure
```text
ll1_parser_package/
  src/
    main.cpp
    grammar.cpp / grammar.h
    first_follow.cpp / first_follow.h
    parser.cpp / parser.h
    stack.cpp / stack.h
    tree.cpp / tree.h
    error_handler.cpp / error_handler.h
  input/
    grammar1.txt ... grammar4.txt
    grammar1_valid.txt / grammar1_errors.txt / grammar1_edge_cases.txt
    grammar2_valid.txt / grammar2_errors.txt / grammar2_edge_cases.txt
    grammar3_valid.txt / grammar3_errors.txt / grammar3_edge_cases.txt
    grammar4_valid.txt / grammar4_errors.txt / grammar4_edge_cases.txt
  output/
    grammar1/
    grammar2/
    grammar3/
    grammar4/
  docs/
    report_outline.md
  Makefile
  README.md
```

## What this implementation supports
- Reading a CFG from file
- Left factoring
- Direct and indirect left recursion removal
- FIRST set computation
- FOLLOW set computation
- LL(1) parsing table construction
- LL(1) conflict detection
- Stack-based predictive parsing
- Panic-mode style error recovery
- Parse tree generation for accepted strings
- Batch processing for multiple grammars

## Grammar file format
One production per line.

Use this format:
```text
NonTerminal -> production1 | production2 | production3
```

Rules used here:
- Non-terminals must be multi-character names starting with uppercase, for example `Expr`, `Term`, `Factor`
- Terminals are written as normal tokens such as `id`, `+`, `if`, `then`
- Tokens on the right-hand side must be separated by spaces
- Epsilon can be written as `epsilon` or `@`

Example:
```text
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```

## Input string file format
- One input string per line
- Tokens separated by spaces
- Each input file must belong to **one grammar only**
- Do **not** mix strings from different grammars in one file

Example:
```text
id + id * id
( id + id ) * id
```

## Compilation instructions
From the project root:
```bash
make
```

This creates the executable:
```bash
./ll1_parser
```

## Execution instructions
### Option 1: Run all included sample grammars
```bash
./ll1_parser
```
This reads all `grammar*.txt` files inside `input/` and writes results to the matching folders in `output/`.

### Option 2: Run one grammar with one input file
```bash
./ll1_parser input/grammar2.txt input/grammar2_valid.txt output/custom_grammar2
```

## Output files generated
For each grammar, the program writes:
- `grammar_transformed.txt`
- `first_follow_sets.txt`
- `parsing_table.txt`
- `summary.txt`
- `parsing_trace_valid.txt`
- `parsing_trace_errors.txt`
- `parsing_trace_edge_cases.txt`
- `parse_trees.txt`

If a transformed grammar is not LL(1), parsing is skipped and the table output explains the conflict.

## Included sample grammars
### Grammar 1
Simple LL(1) grammar with epsilon.

### Grammar 2
Expression grammar with left recursion that must be removed.

### Grammar 3
Statement grammar that becomes **non-LL(1)** after factoring because of the dangling-else conflict.

### Grammar 4
Indirect left recursion test case from the assignment.

## Known limitations
- The parser only performs actual parsing when the transformed grammar is LL(1)
- The parse tree is printed in an indented text format, not graphical format
- Error positions are reported as token positions, not raw character offsets
- This is a guide implementation, so you should still read the code and adapt/report it in your own style before submission

## Suggested submission improvements
Before final submission, replace the placeholders below:
- Team names and roll numbers in this README
- `docs/report_outline.md` with your final `docs/report.pdf`
- Add screenshots and your own report discussion
