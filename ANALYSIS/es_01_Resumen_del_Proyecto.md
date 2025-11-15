# 1. Resumen del Proyecto

UCraft es un servidor de Minecraft minimalista escrito completamente en C. Su objetivo principal es proporcionar un servidor que pueda funcionar en hardware con recursos extremadamente limitados, como microcontroladores. Sacrifica la gran cantidad de características de un servidor "vanilla" estándar de Minecraft por un bajo consumo de memoria y un uso reducido de la CPU.

El servidor implementa solo lo suficiente del protocolo de Minecraft para permitir que los jugadores se conecten con un cliente de Minecraft estándar (versión 1.21.9) y participen en un minijuego simple y pre-codificado: TNT Run.

## Arquitectura

Arquitectónicamente, el proyecto es una única aplicación de C multihilo construida con CMake. Utiliza una estructura modular con una clara separación de responsabilidades:

*   **Redes:** `socketio.c` maneja la comunicación de sockets TCP en bruto, escuchando las conexiones entrantes y gestionando la transferencia de datos.
*   **Manejo del Protocolo:** `c2s.c` (Cliente a Servidor) analiza los paquetes entrantes, y `s2c.c` (Servidor a Cliente) serializa los paquetes salientes.
*   **Lógica del Juego:** `game.c` contiene las reglas específicas y la gestión del estado para el minijuego TNT Run.
*   **Gestión de Jugadores:** `player.c` gestiona todos los datos y el estado de los jugadores conectados en una lista enlazada.
*   **Soporte Multiplataforma:** El proyecto utiliza CMake para su sistema de compilación e incluye cabeceras de envoltura (`wrapper_unix.h`, `wrapper_win.h`) para abstraer las llamadas a la API específicas de la plataforma.
*   **Características Opcionales:** Incluye características como la autenticación en modo online (`encryption.c`, `https.c`) que pueden ser compiladas o excluidas para intercambiar funcionalidad por un tamaño de binario más pequeño.
