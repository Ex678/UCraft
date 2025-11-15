# 4. Simulación de Compilación y Ejecución

Este documento describe el proceso de compilación y ejecución del servidor UCraft.

### Simulación de Compilación

Realizarías estos pasos en tu terminal, comenzando desde el directorio raíz del proyecto.

1.  **`mkdir build && cd build`**
    *   **Acción:** Crea un nuevo directorio llamado `build` y luego navega hacia él. Es una práctica estándar para proyectos de CMake mantener los archivos compilados separados del código fuente.
    *   **Salida:** El prompt de tu terminal ahora mostrará que estás en el directorio `build`.

2.  **`cmake ..`**
    *   **Acción:** Este comando invoca a CMake. El `..` le indica que busque el archivo principal `CMakeLists.txt` en el directorio padre. CMake leerá la configuración del proyecto, encontrará las dependencias y generará un `Makefile` nativo adaptado a tu sistema.
    *   **Salida:** Verás una serie de mensajes de configuración de CMake, terminando con algo como:
        ```
        -- Configuring done
        -- Generating done
        -- Build files have been written to: /ruta/a/UCraft/build
        ```

3.  **`make`**
    *   **Acción:** Este comando lee el `Makefile` generado por CMake y ejecuta los comandos de compilación. Compilará todos los archivos fuente (`.c`) en archivos objeto (`.o`) y luego los enlazará con las bibliotecas necesarias para crear el ejecutable final.
    *   **Salida:** Verás la salida del compilador para cada archivo, un paso final de enlazado, y luego la salida del comando `size`:
        ```
        [ 10%] Building C object ...
        ...
        [100%] Linking C executable src/UCraft
        [100%] Built target UCraft
        size --format=berkeley UCraft
           text    data     bss     dec     hex filename
          45056    1024     512   46592    b600 UCraft
        ```

Al final de este proceso, tendrás un único archivo ejecutable ubicado en `build/src/UCraft`.

### Simulación de Ejecución

Ahora, ejecutas el servidor desde el directorio `build`.

1.  **`./src/UCraft`**
    *   **Acción:** Ejecutas el programa compilado.
    *   **Pasos Internos:**
        1.  Se llama a la función `main` en `main.c`.
        2.  Se configura un manejador de señales para apagar el servidor de forma ordenada con `Ctrl+C`.
        3.  Se llama a `UCraftStart`, que inicializa todos los módulos del servidor.
        4.  El servidor crea un socket TCP, lo asocia al puerto `25565` y lo pone en estado de escucha.
        5.  El servidor entra en su bucle principal `while(1)`.
        6.  Llama a `select()`, que bloquea el programa y espera actividad en la red, sin consumir casi recursos de la CPU mientras está inactivo.
    *   **Salida:** La consola mostrará los mensajes de inicio:
        ```
        [INFO]: Listening on *:25565
        [INFO]: UCraft server started!
        [INFO]: Supported client version: 1.21.9
        ```

El servidor ahora está en funcionamiento y esperando a que un jugador se conecte.
