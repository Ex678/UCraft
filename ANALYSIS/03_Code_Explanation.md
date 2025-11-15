# 3. Detailed File-by-File Code Explanation

This document provides a detailed breakdown of each module in the UCraft source code.

### Configuration (`config.h`, `config_adv.h`)

*   **`config.h`**: Contains the primary, user-facing server settings. This includes the server `PORT`, `MAX_PLAYERS`, whether `ONLINE_MODE` is enabled, the world spawn point (`SPAWN_X`, `SPAWN_Y`, `SPAWN_Z`), the default `GAMEMODE`, `DIFFICULTY`, and the server's Message of the Day (`MOTD`).
*   **`config_adv.h`**: Contains more technical, low-level settings that are less likely to be changed. This includes the server's `TICK_TIME_MS` (defining the tick rate), network buffer sizes (`READBUFSIZE`), authentication server details, and memory allocation parameters.

### Main Application Logic (`main.c`, `UCraft.c`, `UCraft.h`)

*   **`main.c`**: This is the C program's entry point. Its sole purpose is to initialize the server in a controlled way. It sets up a signal handler to catch `Ctrl+C` for a graceful shutdown and then calls the main `UCraftStart` function.
*   **`UCraft.c`**: This is the most important file, containing the server's core logic and main `while(1)` loop.
    *   **`UCraftStart(...)`**: Initializes all modules (encryption, networking) and enters the main loop.
    *   **Main Loop**: The loop's core is the `select()` system call, which efficiently waits for network activity on all connected sockets (the main server socket and all player sockets). This non-blocking I/O is the key to the server's low resource usage.
    *   **`c2sHandler(...)`**: Processes all incoming data from players, progressing through the connection states (Status, Login, Configuration, Play) and dispatching to the correct packet handlers in `c2s.c`.
    *   **`s2cHandler(...)`**: Iterates through all players and sends any pending outgoing packets based on event flags (e.g., `spawn_event`, `chat_event`).
*   **`UCraft.h`**: The main header file that declares `UCraftStart` and the global tick counter, `main_tick`.

### Networking (`socketio.c`, `socketio.h`)

This module is the foundation of the server's communication, translating raw byte streams into the specific data types defined by the Minecraft protocol.
*   **Reading:** Provides functions like `readVarInt()`, `readString()`, `readDouble()`, etc. These correctly handle the big-endian byte order ("network byte order") required by the protocol, converting it to the system's native byte order.
*   **Writing:** Provides functions like `sendVarInt()`, `sendString()`, etc. It uses an optimized, multi-buffer system to construct packets efficiently before sending them over the network. It also includes logic to handle non-blocking writes, queueing data to be sent on a later tick if the network is busy.

### Player Management (`player.c`, `player.h`)

This module manages all data related to connected players.
*   **`player.h`**: Defines the core `player_t` structure, which holds everything the server needs to know about a player: their name, file descriptor, position, rotation, and a large number of single-bit "event" flags that drive the server's logic.
*   **`player.c`**: Implements a singly linked list to manage all active `player_t` objects. It provides the core functions to add a new player when they connect (`playerAdd`), safely remove and clean up all resources for a player when they disconnect (`playerRemove`), and various functions to query the player list.

### Game Logic (`game.c`, `game.h`)

This module implements the complete gameplay logic for the server's built-in "TNT Run" minigame.
*   **`game.h`**: Defines the `gameData_t` struct (for global game state, like the arena floor) and the `gamePlayerData_t` struct (for per-player game state, like whether they are spectating).
*   **`game.c`**: Contains the game's rules and state machine. It has functions to `drawArena`, `startGame`, and `resetPlayer` (when a player is eliminated). The primary logic is in `gamePlayerGlobalTick`, which is called for each active player every server tick to check if they have fallen, remove blocks they have run over, and check for a win condition.

### Protocol Implementation (`c2s.c`, `s2c.c`, and headers)

These modules map directly to the Minecraft protocol specification.
*   **`c2s.c` / `c2s.h`**: Handles all **Client-to-Server** packets for the Configuration and Play states. It uses an efficient dispatch table (an array of function pointers) where the packet ID is used as an index to directly call the handler function. Most handlers are empty stubs, but essential ones like `PlayC2S_move_player_pos_rot`, `PlayC2S_chat`, and `PlayC2S_keep_alive` are implemented.
*   **`s2c.c` / `s2c.h`**: Handles all **Server-to-Client** packets. It's a library of functions where each function constructs one specific type of packet (e.g., `PlayS2Clogin`, `PlayS2Cchunk`, `PlayS2Cblock`) by calling the `socketio` write functions in the correct sequence.

### Utilities and Helpers

*   **`util.c` / `log.c`**: Provide simple helper functions for hex-dumping memory for debugging (`hexDump`) and formatted console logging (`printl`).
*   **`encryption.c`**: Implements the cryptographic handshake for `ONLINE_MODE`, using the `mbedtls` library to handle RSA key generation and AES stream cipher initialization.
*   **`https.c`**: Implements an HTTPS client, also using `mbedtls`, to connect to Mojang's authentication servers. This is used to verify a player's session and retrieve their skin profile when `ONLINE_MODE_AUTH` is enabled. It uses the `lwjson` library to parse the JSON response from the server.
