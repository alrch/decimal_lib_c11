# Decimal Lib (C11)

A fixed-point decimal arithmetic library written in C11, developed with an emphasis on reliability, testability, and standards compliance.

## Project Goals

- Implement a library for working with decimal numbers without loss of precision  
- Ensure correct handling of financial and scientific calculations sensitive to rounding errors by providing exact computations without using `float` or `double`  
- Adhere to **pure C11** principles: no external dependencies, POSIX-compliant  
- Achieve **high unit test coverage (>90%)**  
- Apply practices of **modular design** and **clear separation of responsibilities**  
- Provide safe error handling through explicit return codes  
- Collaborative development in a team of 2 using Git, merge requests, and mandatory code reviews  

## Tech Stack

- **C11** — language standard, no extensions  
- **Check** — unit testing framework  
- **Makefile** — build automation, testing, and example management  

## Quick Start

```bash
git clone https://github.com/alrch/decimal_lib_c11 
cd decimal_lib_c11/src

# Install dependencies (Ubuntu/Debian)
sudo apt install libcheck-dev

# Build static library
make s_decimal.a

# Run tests
make test
```

## Features

- Support for decimal numbers in the range from **−79,228,162,514,264,337,593,543,950,335** to **+79,228,162,514,264,337,593,543,950,335**  
- Precision up to **28 significant digits** (scale factor from 10⁰ to 10²⁸)  
- Preservation of trailing zeros (e.g., `1.200` ≠ `1.2` in representation but equal in comparison)  
- Basic arithmetic operations: addition, subtraction, multiplication, division  
- Number comparisons (`==`, `<`, `>`, `<=`, `>=`, `!=`)  
- Conversion between `int`, `float`, and `s_decimal`  
- Utility functions: `floor`, `round`, `truncate`, `negate`  
- Safe error handling for:
  - division by zero  
  - overflow (number too large or too small)  
- Clean public API exposed through a single header file  
- Zero external dependencies  

## Available Functions

### Arithmetic Operations

All functions take two operands and a pointer to the result. They return an error code:

- `0` — OK  
- `1` — number too large (or +∞)  
- `2` — number too small (or −∞)  
- `3` — division by zero  

```c
int s_add(s_decimal value_1, s_decimal value_2, s_decimal *result);
int s_sub(s_decimal value_1, s_decimal value_2, s_decimal *result);
int s_mul(s_decimal value_1, s_decimal value_2, s_decimal *result);
int s_div(s_decimal value_1, s_decimal value_2, s_decimal *result);
```

> When the result of an operation exceeds the 96-bit mantissa, **bankers’ rounding** (round half to even) is applied.

---

### Comparison Operators

Return:
- `0` — FALSE  
- `1` — TRUE  

```c
int s_is_less(s_decimal a, s_decimal b);
int s_is_less_or_equal(s_decimal a, s_decimal b);
int s_is_greater(s_decimal a, s_decimal b);
int s_is_greater_or_equal(s_decimal a, s_decimal b);
int s_is_equal(s_decimal a, s_decimal b);
int s_is_not_equal(s_decimal a, s_decimal b);
```

---

### Conversion Functions

Return:
- `0` — OK  
- `1` — conversion error  

```c
// From primitives to decimal
int s_from_int_to_decimal(int src, s_decimal *dst);
int s_from_float_to_decimal(float src, s_decimal *dst);

// From decimal to primitives
int s_from_decimal_to_int(s_decimal src, int *dst);
int s_from_decimal_to_float(s_decimal src, float *dst);
```

> **Notes:**
> - Converting `float` → `decimal`: only numbers with |x| ≥ 1e-28 and |x| ≤ MAX are supported; values with more than 7 significant decimal digits are rounded.
> - Converting `decimal` → `int`: fractional part is **discarded** (`0.9` → `0`).

---

### Other Functions

Return:
- `0` — OK  
- `1` — calculation error  

```c
int s_floor(s_decimal value, s_decimal *result);        // Rounds toward negative infinity
int s_round(s_decimal value, s_decimal *result);        // Rounds to nearest integer
int s_truncate(s_decimal value, s_decimal *result);     // Discards fractional part
int s_negate(s_decimal value, s_decimal *result);       // Multiplies by -1
```

---

## Architecture

The project follows principles of **encapsulation** and **clean interface**:

- Internal number representation is hidden from the user  
- All operations return a status code (`DECIMAL_OK`, `DECIMAL_ERROR_...`)  
- Logic is fully decoupled from I/O and platform-specific code  

### Project Structure

```md
.
├── include/
│   └── s_decimal.h          # The only public header — library interface for users
├── lib/
│   ├── s_decimal.c          # Core implementation: creation, copying, basic operations
│   ├── s_math.c             # Arithmetic operations: add, sub, mul, div
│   ├── s_compare.c          # Comparison functions: eq, lt, gt, le, ge, ne
│   ├── s_convert.c          # String conversion (to/from string)
│   ├── s_other_functions.c  # Utility functions: is_zero, truncate, normalize, etc.
│   ├── s_helpers.c          # Helper functions (parsing, normalization, scale handling)
│   └── *.h                  # Corresponding internal headers (not meant for direct inclusion)
├── tests/
│   └── tests.c              # Unit tests for all public functions (Check framework)
└── Makefile                 # Static library build, test execution, coverage reporting
```

> All `.h` files inside `lib/` are used solely for internal modularity and are **not intended for direct inclusion**. Users include only `#include "s_decimal.h"`.

## Testing

- All public functions are covered by unit tests  
- The **Check** framework is used for isolated, repeatable test cases  
- Critical scenarios verified:
  - correctness of arithmetic operations  
  - behavior on division by zero  
  - overflow handling  
  - parsing of edge-case and invalid input strings  
  - idempotency and commutativity of operations  

Run tests:
```bash
make test
```