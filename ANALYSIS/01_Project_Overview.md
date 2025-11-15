# 1. Project Overview

UCraft is a minimalist Minecraft server written entirely in C. Its primary goal is to provide a server that can run on hardware with extremely limited resources, such as microcontrollers. It sacrifices the vast features of a standard "vanilla" Minecraft server for a small memory footprint and low CPU usage.

The server implements just enough of the Minecraft protocol to allow players to connect with a standard Minecraft client (version 1.21.9) and participate in a simple, pre-coded minigame: TNT Run.

## Architecture

Architecturally, the project is a single, multi-threaded C application built with CMake. It uses a modular structure with a clear separation of concerns:

*   **Networking:** `socketio.c` handles raw TCP socket communication, listening for incoming connections and managing data transfer.
*   **Protocol Handling:** `c2s.c` (Client-to-Server) parses incoming packets, and `s2c.c` (Server-to-Client) serializes outgoing packets.
*   **Game Logic:** `game.c` contains the specific rules and state management for the TNT Run minigame.
*   **Player Management:** `player.c` manages all data and state for connected players in a linked list.
*   **Cross-Platform Support:** The project uses CMake for its build system and includes wrapper headers (`wrapper_unix.h`, `wrapper_win.h`) to abstract away platform-specific API calls.
*   **Optional Features:** It includes features like online-mode authentication (`encryption.c`, `https.c`) that can be compiled in or out to trade functionality for a smaller binary size.
