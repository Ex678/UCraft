# 2. Build Process Analysis

The project uses CMake for a cross-platform build process that is defined by two main files: `CMakeLists.txt` in the root directory and `src/CMakeLists.txt`.

### Root `CMakeLists.txt`

The build process starts at the root of the project.

*   **`cmake_minimum_required(VERSION 3.16)`**: Specifies that CMake version 3.16 or higher is needed.
*   **`project(UCraft)`**: Sets the project's name to "UCraft".
*   **`include(...)`**: Includes scripts from the `3rdparty/cmake` directory to build and link the `mbedtls` and `lwjson` libraries.
*   **`set(CMAKE_C_STANDARD 11)`**: Sets the C language standard to C11.
*   **`add_subdirectory(src)`**: Instructs CMake to descend into the `src` directory and process the `CMakeLists.txt` file found there.

### `src/CMakeLists.txt`

This file defines how the main executable is built.

*   **`add_executable(${PROJECT_NAME} ...)`**: This is the core command that creates the `UCraft` executable. It compiles and links all the listed `.c` files (`main.c`, `UCraft.c`, etc.).
*   **`target_include_directories(...)`**: Tells the compiler where to find the project's header files (`include/UCraft` and the project root).
*   **Platform-Specific Configuration**:
    *   **`if(UNIX)`**: For UNIX-like systems, it sets strict compiler flags (`-Werror`, `-Wall`, `-Wextra`) to enforce code quality and links the math library.
*   **`target_link_libraries(...)`**: Links the final executable with the `mbedtls` and `lwjson` libraries.
*   **`add_custom_command(...)`**: On UNIX systems, this adds a post-build step to run the `size` utility on the final executable, which is useful for tracking its memory footprint.

### Summary of the Build Process

When you run `cmake .. && make` in the `build` directory:

1.  CMake reads the configuration and generates a native build environment (like a `Makefile`).
2.  The `make` command first compiles the third-party dependencies (`mbedtls`, `lwjson`).
3.  Then, it compiles all the C source files from the `src` directory into intermediate object files.
4.  Finally, it links these object files with the libraries to create a single executable file named `UCraft` inside the `build/src` directory.
