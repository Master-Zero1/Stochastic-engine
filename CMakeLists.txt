# Require at least CMake 3.20 (needed for clean C++20 support and CMakePresets.json).
cmake_minimum_required(VERSION 3.20)

# Name the project, set its version, and tell CMake this is a C++-only project (CXX).
# Specifying LANGUAGES CXX skips checking for a C compiler, speeding up configure.
project(stochastic_engine VERSION 0.1.0 LANGUAGES CXX)

# ==============================================================================
# 1. Global C++20 & Tooling Settings
# ==============================================================================

# Use the C++20 standard for all targets in this project.
set(CMAKE_CXX_STANDARD 20)

# Fail immediately if the compiler does not support C++20 (do not silently fall back to C++17).
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Disable compiler-specific extensions (uses -std=c++20 instead of GCC's -std=gnu++20).
set(CMAKE_CXX_EXTENSIONS OFF)

# Generate build/<preset>/compile_commands.json so VS Code IntelliSense and clangd
# know your exact include paths and compiler flags.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ==============================================================================
# 2. Configurable Build Options (Toggled via CLI or CMakePresets.json)
# ==============================================================================

# Creates a boolean switch: -DSE_ENABLE_SANITIZERS=ON/OFF (defaults to OFF).
# Sanitizers - bug detectors
option(SE_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Creates a boolean switch: -DSE_WARNINGS_AS_ERRORS=ON/OFF (defaults to OFF locally, ON in CI).
option(SE_WARNINGS_AS_ERRORS "Treat all compiler warnings as errors (-Werror)" OFF)

# ==============================================================================
# 3. Core Library Target (se_lib)
# ==============================================================================

# Define a header-only library target named 'se_lib'.
# INTERFACE means it has no .cpp files to compile on its own; instead, it passes
# its include paths and compiler flags down to any target that links against it.
add_library(se_lib INTERFACE)

# Tell any target linking 'se_lib' to search the 'include/' directory for headers.
# ${CMAKE_CURRENT_SOURCE_DIR} is the absolute path to the folder containing this CMakeLists.txt.
target_include_directories(se_lib INTERFACE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Start a list of strict compiler warning flags:
#   -Wall      : enable standard warnings
#   -Wextra    : enable extra warnings not covered by -Wall
#   -Wpedantic : enforce strict ISO C++ compliance
set(SE_COMPILE_FLAGS -Wall -Wextra -Wpedantic)

# If -DSE_WARNINGS_AS_ERRORS=ON was passed, turn any warning into a hard build error.
if(SE_WARNINGS_AS_ERRORS)
  list(APPEND SE_COMPILE_FLAGS -Werror)
endif()

# If -DSE_ENABLE_SANITIZERS=ON was passed, enable runtime bug detectors:
#   -fsanitize=address,undefined : catches out-of-bounds reads, use-after-free, signed overflow, etc.
#   -fno-omit-frame-pointer      : keeps stack traces clean and readable when a sanitizer triggers
if(SE_ENABLE_SANITIZERS)
  list(APPEND SE_COMPILE_FLAGS -fsanitize=address,undefined -fno-omit-frame-pointer)
endif()

# Attach the warning and sanitizer flags to 'se_lib' so every consumer inherits them.
target_compile_options(se_lib INTERFACE ${SE_COMPILE_FLAGS})

# Sanitizers also require runtime libraries at link time, so pass the flag to the linker too.
if(SE_ENABLE_SANITIZERS)
  target_link_options(se_lib INTERFACE -fsanitize=address,undefined)
endif()

# ==============================================================================
# 4. Testing with Catch2 (via FetchContent)
# ==============================================================================

# Load CMake's built-in testing module. This automatically creates the BUILD_TESTING option (default ON).
include(CTest)

# Only download Catch2 and compile tests if BUILD_TESTING is ON.
if(BUILD_TESTING)
  # Load CMake's built-in module for downloading external Git repositories at configure time.
  include(FetchContent)

  # Declare where to fetch Catch2 from and pin an exact release tag for reproducibility.
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.7.1
  )

  # Download (if not already cached in build/) and configure Catch2, exposing Catch2::Catch2WithMain.
  FetchContent_MakeAvailable(Catch2)

  # Define the test runner executable named 'se_tests' and list its source files.
  # As you add new test files in later blocks, append them here.
  add_executable(se_tests
    tests/test_smoke.cpp
    tests/test_core.cpp
  )

  # Link 'se_tests' against:
  #   - se_lib                  : gives it access to include/ and all warning/sanitizer flags
  #   - Catch2::Catch2WithMain  : gives it Catch2 macros and a pre-built main() function
  # PRIVATE means these dependencies are used to build 'se_tests' and aren't exported further.
  target_link_libraries(se_tests PRIVATE
    se_lib
    Catch2::Catch2WithMain
  )

  # Load Catch2's CMake helper script (made available by FetchContent_MakeAvailable above).
  include(Catch)

  # Automatically inspect 'se_tests' after compiling and register every TEST_CASE with ctest.
  catch_discover_tests(se_tests)
endif()