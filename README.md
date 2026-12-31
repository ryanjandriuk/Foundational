# Foundational

A C++20 library for building, simplifying and proving symbolic logic expressions.

## Features

- Propositional logic: AND, OR, NOT, implication and equivalence
- First-order logic: predicates with universal and existential quantifiers
- Simplification of expressions, with an optional step-by-step trace
- Comparison of expressions regardless of operand order or bound variable names
- Basic set theory definitions

## Requirements

- CMake 3.20 or newer
- A C++20 compiler (MSVC, GCC or Clang)

## Installation

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF -DFOUNDATIONAL_BUILD_EXAMPLES=OFF
cmake --build build --config Release
cmake --install build --config Release --prefix /path/to/foundational
```

Then use it from your own CMake project:

```cmake
find_package(Foundational 0.1 CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE Foundational::Foundational)
```

If you installed to a custom location, configure your project with
`-DCMAKE_PREFIX_PATH=/path/to/foundational`.

## Usage

```cpp
#include <Foundational/Foundational.h>
#include <iostream>

using namespace Foundational;

int main()
{
    Object x('x'), socrates(L"Socrates");
    Predicate man(L"Man"), mortal(L"Mortal");

    // If every man is mortal and Socrates is a man, then Socrates is mortal.
    Node argument = IMPLIES(
        AND(FOR_ALL(x, IMPLIES(man(x), mortal(x))), man(socrates)),
        mortal(socrates));

    argument.Reduce();

    std::cout << (argument == Truth ? "Proved" : "Not proved") << '\n';
}
```

`Reduce()` simplifies an expression in place and returns a trace of the steps it
took. If you don't need the trace, turn it off for faster results:

```cpp
argument.Reduce({ ReductionTraceMode::None });
```

An expression that reduces to `Truth` is always true. Not every valid
first-order expression will reduce to `Truth`, and large expressions can take a
long time to reduce.

## Examples

[`examples/tautology_proofs`](examples/tautology_proofs) proves nine arguments,
from modus ponens to the infinitude of primes, and prints each step. The
number theory proofs take standard lemmas as premises.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DFOUNDATIONAL_BUILD_EXAMPLES=ON
cmake --build build --config Release --target FoundationalTautologyProofs
```

## Running the tests

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Contributing

Bug reports and pull requests are welcome. Please add tests for any change in
behavior and make sure the test suite passes.

## Author

Created by Ryan Andriuk.

## License

Released under the [MIT License](LICENSE).
