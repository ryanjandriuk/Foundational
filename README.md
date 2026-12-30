# Foundational

Foundational is a C++20 static library for constructing and reducing symbolic logic expressions. It includes Boolean algebra reductions, first-order quantifiers, expression comparison, and foundational set-theory definitions.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler. Tested with:
  - MSVC 19.38
  - GCC 13.3
  - Clang (Intel oneAPI 2025.0)

The project is continuously checked on Windows, Linux, and macOS.

## Build and install

Configure a release build without the tests or examples, then install Foundational
to a prefix:

```sh
cmake -S . -B build -DBUILD_TESTING=OFF -DFOUNDATIONAL_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
cmake --install build --config Release --prefix /path/to/foundational
```

`--config Release` is required by multi-configuration generators such as Visual Studio and is harmless with single-configuration generators.

## Use from a CMake project

Consume the installed package with CMake:

```cmake
find_package(Foundational 0.1 CONFIG REQUIRED)

add_executable(example main.cpp)
target_link_libraries(example PRIVATE Foundational::Foundational)
```

Point CMake at a non-system installation with `-DCMAKE_PREFIX_PATH=/path/to/foundational`.

Example:

```cpp
#include <Foundational/Foundational.h>

using namespace Foundational;

int main()
{
    Proposition a('a');
    Node expression = AND(a, NOT(a));

    expression.Reduce();

    return expression == Proposition(false) ? 0 : 1;
}
```

`Reduce()` records a full `ReductionInfo` trace by default. When only the reduced
expression is needed, disable tracing to avoid expression snapshots:

```cpp
expression.Reduce({ ReductionTraceMode::None });
```

Both modes apply the same reduction rules and produce the same expression.

## Tautology proof example

The `examples/tautology_proofs` project reduces nine proof arguments to `TRUE`.
Alongside common propositional patterns, it includes quantified applications of
Euclid's lemma and divisibility of linear combinations, plus contradiction
arguments for the irrationality of `sqrt(2)` and the infinitude of primes. The
standard number-theory lemmas are encoded as premises; the example verifies that
the conclusions follow logically from them.

The example prints the complete reduction trace for each proof. Set
`ShowReductionInfo` to `false` near the top of its `main.cpp` to print only the
results.

Build and run it from this repository with:

```sh
cmake -S . -B build -DFOUNDATIONAL_BUILD_EXAMPLES=ON
cmake --build build --config Release --target FoundationalTautologyProofs
ctest --test-dir build -C Release -R TautologyProofs --output-on-failure
```

It can also be built as a standalone project against an installed Foundational package:

```sh
cmake -S examples/tautology_proofs -B example-build -DCMAKE_PREFIX_PATH=/path/to/foundational
cmake --build example-build --config Release
```

## Run the test suite

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Create a distributable package

After configuring and building the project:

```sh
cpack --config build/CPackConfig.cmake -C Release
```

This produces a versioned archive containing the static library, public headers, CMake package metadata, README, and license.

## Project layout

- `Foundational/` - library headers and implementation
- `Foundational/Reductions/` - Boolean algebra reduction rules
- `examples/tautology_proofs/` - runnable implication-as-tautology examples
- `tests/` - CTest executables, including a soundness fuzzer that checks reductions against random finite models
- `CMakeLists.txt` - build, test, install, export, and packaging rules

## License

Foundational is available under the [MIT License](LICENSE).
