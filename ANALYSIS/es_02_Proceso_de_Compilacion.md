# 2. Análisis del Proceso de Compilación

El proyecto utiliza CMake para un proceso de compilación multiplataforma que se define en dos archivos principales: `CMakeLists.txt` en el directorio raíz y `src/CMakeLists.txt`.

### `CMakeLists.txt` Raíz

El proceso de compilación comienza en la raíz del proyecto.

*   **`cmake_minimum_required(VERSION 3.16)`**: Especifica que se necesita CMake versión 3.16 o superior.
*   **`project(UCraft)`**: Establece el nombre del proyecto como "UCraft".
*   **`include(...)`**: Incluye scripts del directorio `3rdparty/cmake` para compilar y enlazar las bibliotecas `mbedtls` y `lwjson`.
*   **`set(CMAKE_C_STANDARD 11)`**: Establece el estándar del lenguaje C a C11.
*   **`add_subdirectory(src)`**: Indica a CMake que descienda al directorio `src` y procese el archivo `CMakeLists.txt` que se encuentra allí.

### `src/CMakeLists.txt`

Este archivo define cómo se construye el ejecutable principal.

*   **`add_executable(${PROJECT_NAME} ...)`**: Este es el comando central que crea el ejecutable `UCraft`. Compila y enlaza todos los archivos `.c` listados.
*   **`target_include_directories(...)`**: Indica al compilador dónde encontrar los archivos de cabecera del proyecto (`include/UCraft` y el directorio raíz del proyecto).
*   **Configuración Específica de la Plataforma**:
    *   **`if(UNIX)`**: Para sistemas tipo UNIX, establece flags de compilador estrictos (`-Werror`, `-Wall`, `-Wextra`) para forzar la calidad del código y enlaza la biblioteca matemática.
*   **`target_link_libraries(...)`**: Enlaza el ejecutable final con las bibliotecas `mbedtls` y `lwjson`.
*   **`add_custom_command(...)`**: En sistemas UNIX, esto añade un paso posterior a la compilación para ejecutar la utilidad `size` en el ejecutable final, lo cual es útil para rastrear su huella de memoria.

### Resumen del Proceso de Compilación

Cuando ejecutas `cmake .. && make` en el directorio `build`:

1.  CMake lee la configuración y genera un entorno de compilación nativo (como un `Makefile`).
2.  El comando `make` primero compila las dependencias de terceros (`mbedtls`, `lwjson`).
3.  Luego, compila todos los archivos fuente de C del directorio `src` en archivos objeto intermedios.
4.  Finalmente, enlaza estos archivos objeto con las bibliotecas para crear un único archivo ejecutable llamado `UCraft` dentro del directorio `build/src`.
