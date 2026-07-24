# Logic

Logic is a C++20 static library for constructing and reducing symbolic logic expressions. It includes Boolean algebra reductions, first-order quantifiers, expression comparison, and foundational set-theory definitions.

## Requirements

- CMake 3.20 or newer
- A C++20 compiler:
  - MSVC 19.30 or newer
  - GCC 10 or newer
  - Clang 12 or newer

The project is continuously checked on Windows, Linux, and macOS.

## Build and test

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

`--config Release` is required by multi-configuration generators such as Visual Studio and is harmless with single-configuration generators.

## Use from a CMake project

Install Logic to a prefix:

```sh
cmake --install build --config Release --prefix /path/to/logic
```

Then consume the installed package:

```cmake
find_package(Logic 0.1 CONFIG REQUIRED)

add_executable(example main.cpp)
target_link_libraries(example PRIVATE Logic::Foundational)
```

Point CMake at a non-system installation with `-DCMAKE_PREFIX_PATH=/path/to/logic`.

Example:

```cpp
#include <Foundational/Foundational.h>

using namespace Winston::Math::Foundational;

int main()
{
    Proposition a('a');
    Node expression = AND(a, NOT(a));

    expression.Reduce();

    return expression == Proposition(false) ? 0 : 1;
}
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
- `tests/` - CTest executables, including the cases migrated from the former `main.cpp`
- `CMakeLists.txt` - build, test, install, export, and packaging rules

## License

Logic is available under the [MIT License](LICENSE).
