# 5. Estrategia de Expansión

Expandir Ucraft a un servidor que se asemeje a una experiencia vanilla es una tarea monumental. La clave es abordarlo de manera incremental, construyendo sobre la base existente en un orden lógico.

### Fase 1: Cambios Fundamentales - El Mundo

Antes de añadir nuevas características, la arquitectura central necesita ser expandida de una arena de minijuego temporal a un mundo persistente.

1.  **Representación de un Mundo Persistente:**
    *   **Problema:** El "mundo" actual es solo una máscara de bits temporal para la arena de TNT Run.
    *   **Solución:**
        *   Definir una estructura `Chunk` que pueda contener un área de bloques de 16x16x384.
        *   Crear una estructura `World` que gestione una colección de objetos `Chunk`.

2.  **Almacenamiento de Chunks:**
    *   **Problema:** El mundo no se guarda en el disco.
    *   **Solución:** Implementar un sistema de guardado y carga de chunks. El formato estándar es NBT, pero un formato binario personalizado más simple podría ser un primer paso.

3.  **Generación Básica del Mundo:**
    *   **Problema:** El mundo está vacío.
    *   **Solución:** Implementar un generador de mundo súper plano simple.

4.  **Interacción con Bloques:**
    *   **Problema:** Los jugadores no pueden romper o colocar bloques.
    *   **Solución:**
        *   Implementar el manejador de paquetes `PlayC2S_player_action`.
        *   Añadir lógica para modificar los datos de los bloques en las estructuras `Chunk`.
        *   Transmitir paquetes `PlayS2C_block_update` a los jugadores cercanos.

### Fase 2: Bucle de Juego Principal

Una vez que se tiene un mundo persistente y modificable, se pueden añadir mecánicas de supervivencia básicas.

5.  **Sistema de Inventario:**
    *   **Problema:** Los jugadores no tienen inventario.
    *   **Solución:**
        *   Añadir una estructura `Inventory` al objeto `player_t`.
        *   Implementar los paquetes relacionados con el inventario.
        *   Al romper un bloque, crear una entidad de "ítem caído".

6.  **Entidades y Física:**
    *   **Problema:** El servidor solo rastrea a los jugadores como entidades.
    *   **Solución:**
        *   Crear una estructura `Entity` genérica.
        *   Crear una lista global para gestionar todas las entidades activas.
        *   Implementar un bucle de física básico (gravedad y colisión simple).

7.  **Mobs Básicos:**
    *   **Problema:** El mundo está vacío de vida.
    *   **Solución:**
        *   Comenzar con un mob pasivo simple, como un cerdo.
        *   Implementar una IA básica usando una máquina de estados (ej., `VAGANDO`, `INACTIVO`).

### Fase 3: Características Avanzadas

8.  **Crafteo:**
    *   **Problema:** No existe un sistema de crafteo.
    *   **Solución:**
        *   Definir las recetas de crafteo en una estructura de datos.
        *   Implementar los paquetes relacionados con el crafteo para comprobar la entrada del jugador y actualizar su inventario.

9.  **Salud y Combate:**
    *   **Problema:** Los jugadores son invencibles.
    *   **Solución:**
        *   Añadir campos de `health` (salud) y `hunger` (hambre) a la estructura `player_t`.
        *   Implementar la lógica de daño (ej., daño por caída, ataques de mobs).
        *   Usar el paquete `PlayS2C_set_health` para actualizar las barras de salud y hambre del cliente.
