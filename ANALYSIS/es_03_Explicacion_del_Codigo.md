# 3. Explicación Detallada del Código

Este documento proporciona un desglose detallado de cada módulo en el código fuente de UCraft.

### Configuración (`config.h`, `config_adv.h`)

*   **`config.h`**: Contiene la configuración principal del servidor orientada al usuario. Esto incluye el `PORT` (puerto) del servidor, `MAX_PLAYERS` (máximo de jugadores), si el `ONLINE_MODE` (modo online) está activado, el punto de aparición en el mundo (`SPAWN_X`, `SPAWN_Y`, `SPAWN_Z`), el `GAMEMODE` (modo de juego) por defecto, `DIFFICULTY` (dificultad), y el Mensaje del Día (`MOTD`).
*   **`config_adv.h`**: Contiene configuraciones más técnicas y de bajo nivel que es menos probable que se modifiquen. Esto incluye el `TICK_TIME_MS` del servidor (que define la tasa de ticks), tamaños de búfer de red (`READBUFSIZE`), detalles del servidor de autenticación y parámetros de asignación de memoria.

### Lógica Principal de la Aplicación (`main.c`, `UCraft.c`, `UCraft.h`)

*   **`main.c`**: Es el punto de entrada del programa en C. Su único propósito es inicializar el servidor de manera controlada. Establece un manejador de señales para capturar `Ctrl+C` para un apagado ordenado y luego llama a la función principal del servidor, `UCraftStart`.
*   **`UCraft.c`**: Es el archivo más importante, conteniendo la lógica central del servidor y el bucle principal `while(1)`.
    *   **`UCraftStart(...)`**: Inicializa todos los módulos (encriptación, redes) y entra en el bucle principal.
    *   **Bucle Principal**: El núcleo del bucle es la llamada al sistema `select()`, que espera eficientemente la actividad de red en todos los sockets conectados. Esta E/S sin bloqueo es la clave del bajo uso de recursos del servidor.
    *   **`c2sHandler(...)`**: Procesa todos los datos entrantes de los jugadores, progresando a través de los estados de conexión (Status, Login, Configuration, Play) y despachando a los manejadores de paquetes correctos en `c2s.c`.
    *   **`s2cHandler(...)`**: Itera a través de todos los jugadores y envía cualquier paquete saliente pendiente basado en flags de eventos (ej., `spawn_event`, `chat_event`).
*   **`UCraft.h`**: El archivo de cabecera principal que declara `UCraftStart` y el contador de ticks global, `main_tick`.

### Redes (`socketio.c`, `socketio.h`)

Este módulo es la capa de serialización/deserialización. Contiene funciones para leer y escribir los tipos de datos específicos utilizados por el protocolo de Minecraft.
*   **Lectura:** Proporciona funciones como `readVarInt()`, `readString()`, `readDouble()`, etc. Estas manejan correctamente el orden de bytes big-endian ("network byte order") requerido por el protocolo.
*   **Escritura:** Proporciona funciones como `sendVarInt()`, `sendString()`, etc. Utiliza un sistema optimizado de múltiples búferes para construir paquetes de manera eficiente.

### Gestión de Jugadores (`player.c`, `player.h`)

Este módulo gestiona el estado de todos los jugadores conectados.
*   **`player.h`**: Define la gran estructura `player_t`, que contiene toda la información sobre un jugador: nombre, conexión de red, posición y un gran conjunto de flags de bits para la gestión de estados.
*   **`player.c`**: Implementa una lista enlazada para gestionar todos los objetos `player_t` activos. Proporciona las funciones para añadir (`playerAdd`), eliminar de forma segura (`playerRemove`) y consultar la lista de jugadores.

### Lógica del Juego (`game.c`, `game.h`)

Este módulo implementa la lógica de juego completa para el minijuego "TNT Run".
*   **`game.h`**: Define la estructura `gameData_t` (para el estado global del juego) y `gamePlayerData_t` (para el estado del juego por jugador).
*   **`game.c`**: Contiene las reglas del juego. Tiene funciones para `drawArena` (dibujar la arena), `startGame` (iniciar el juego) y `resetPlayer` (cuando un jugador es eliminado). La lógica principal está en `gamePlayerGlobalTick`.

### Implementación del Protocolo (`c2s.c`, `s2c.c`, y cabeceras)

Estos módulos se asignan directamente a la especificación del protocolo de Minecraft.
*   **`c2s.c` / `c2s.h`**: Maneja todos los paquetes de **Cliente a Servidor**. Utiliza una tabla de despacho eficiente (un array de punteros a funciones). La mayoría de los manejadores son stubs vacíos, pero los esenciales como el movimiento, el chat y los keep-alives están implementados.
*   **`s2c.c` / `s2c.h`**: Maneja todos los paquetes de **Servidor a Cliente**. Es una biblioteca de funciones donde cada función construye un tipo específico de paquete (ej., `PlayS2Clogin`, `PlayS2Cchunk`) llamando a las funciones de escritura de `socketio`.

### Utilidades y Ayudantes

*   **`util.c` / `log.c`**: Proporcionan funciones de ayuda para volcar memoria en formato hexadecimal (`hexDump`) y para el registro de logs en consola (`printl`).
*   **`encryption.c`**: Implementa el handshake criptográfico para el `ONLINE_MODE`, usando `mbedtls` para manejar la encriptación RSA y AES.
*   **`https.c`**: Implementa un cliente HTTPS, también usando `mbedtls`, para conectarse a los servidores de autenticación de Mojang y verificar la sesión de un jugador, así como para obtener su perfil de skin.
