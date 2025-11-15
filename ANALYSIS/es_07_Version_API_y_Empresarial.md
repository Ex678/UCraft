# 7. Concepto de Versión API y "Empresarial"

Este documento describe la visión y la viabilidad técnica de evolucionar UCraft hacia una plataforma de servidor extensible y de alto rendimiento, capaz de soportar plugins desarrollados por la comunidad.

### La Visión: Una Alternativa Extensible y de Alto Rendimiento

El objetivo de una versión "Empresarial" o "API" no es competir con los vastos ecosistemas de plugins de Spigot o Paper, sino competir en **rendimiento y eficiencia**.

La propuesta de valor es para los propietarios de servidores que necesitan plugins esenciales (ej., protección de terrenos, economía, comandos personalizados) pero quieren evitar la alta sobrecarga de memoria y CPU de la Máquina Virtual de Java (JVM). Esta versión serviría al significativo punto intermedio entre el servidor central ultraligero y una instancia de Spigot/Paper que consume muchos recursos.

### Viabilidad Técnica: Cómo Construir una API de Plugins en C

Crear una API de plugins en C requiere un sistema potente, estable y lo más seguro posible. Hay dos enfoques principales y probados.

#### Enfoque 1: El Método Nativo (Bibliotecas Compartidas)

Esta es la opción de mayor rendimiento. Los plugins serían compilados por la comunidad como bibliotecas compartidas (`.so` en Linux, `.dll` en Windows).

*   **Cómo Funciona:**
    1.  **Carga:** El servidor usa `dlopen()` (Linux) o `LoadLibrary()` (Windows) al inicio para cargar todos los archivos de un directorio `plugins/`.
    2.  **Inicialización:** El servidor busca una función específica en cada biblioteca cargada, por ejemplo, `ucraft_plugin_init()`.
    3.  **El Manejador de la API (API Handle):** El servidor llama a esta función de inicio y le pasa al plugin una estructura de punteros a funciones (`UCraftAPI`). Esta estructura es el "manejador" del plugin para con el servidor.
    4.  **Sistema de Eventos:** El núcleo de la API sería un sistema de callbacks de eventos. El manejador de la API proporcionaría una función como `register_event(EventType type, void (*callback_function)(...))`.

*   **Ventajas:** Máximo rendimiento posible.
*   **Desventajas:** Menos seguro. Un error en un plugin de C (como una desreferencia de puntero nulo) bloqueará todo el servidor.

#### Enfoque 2: El Método de Scripting Embebido (ej., Lua)

Este es un enfoque más moderno, seguro y fácil de usar.

*   **Cómo Funciona:**
    1.  **Embeber un Intérprete:** El servidor se construye con un intérprete de lenguaje de scripting embebido. [Lua](https://www.lua.org/) (específicamente LuaJIT) es famoso por ser extremadamente ligero, rápido y fácil de integrar con C.
    2.  **Plugins como Scripts:** Los plugins son simples archivos de texto, como `mi_plugin.lua`.
    3.  **Vinculación de la API (Binding):** El servidor "vincula" sus funciones internas de C al entorno de Lua. Por ejemplo, se crearía una función en Lua `server.teleport_player()` que, al ser llamada desde un script, ejecuta la función de C `teleport_player()`.
    4.  **Sistema de Eventos:** El servidor "dispara" eventos en el entorno de Lua. Cualquier script que haya registrado una función para ese evento hará que su función se ejecute.

*   **Ventajas:**
    *   **Seguridad:** Los errores en un script de Lua no bloquearán el servidor.
    *   **Facilidad de Uso:** Escribir plugins en Lua es mucho más fácil que en C.
    *   **Recarga en Caliente (Hot-Reloading):** Se podría añadir un comando para recargar el script de un plugin sin reiniciar el servidor.
*   **Desventajas:** Hay una pequeña sobrecarga de rendimiento en comparación con C nativo, pero para la mayoría de la lógica de los plugins, la velocidad de un compilador JIT como LuaJIT es más que suficiente.

### Recomendación y Hoja de Ruta

Para una versión "Empresarial" centrada en plugins de la comunidad, el **enfoque de Scripting Embebido (Lua) es superior**. La seguridad y facilidad de uso que proporciona fomentarán una comunidad de plugins más saludable y productiva.

Hoja de ruta recomendada:

1.  **Refactorizar el Núcleo:** Abstraer la lógica del servidor en una capa de servicio interna y clara.
2.  **Crear un Bus de Eventos:** Implementar un sistema robusto de despacho de eventos en el código C.
3.  **Integrar LuaJIT:** Añadir la biblioteca LuaJIT al sistema de compilación del proyecto.
4.  **Crear los Vínculos de la API (Bindings):** Escribir el código "pegamento" en C que expone las funciones del servidor y el bus de eventos al entorno de Lua.
5.  **Escribir Plugins de Ejemplo:** Crear algunos plugins simples en Lua (ej., para comandos `/sethome` y `/home`) para probar y refinar la API.
6.  **Documentar la API:** Escribir documentación clara para la comunidad sobre cómo crear plugins usando la API de Lua.
