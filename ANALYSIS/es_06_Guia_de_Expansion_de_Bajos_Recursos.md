# 6. Guía de Expansión de Bajos Recursos

Esta guía proporciona estrategias técnicas detalladas para expandir UCraft a un servidor más rico en características, manteniendo su principio fundamental de consumo mínimo de recursos.

## 1. El Mundo Persistente

El mayor desafío es pasar de una arena temporal en memoria a un mundo persistente que se guarda en disco, sin usar grandes cantidades de RAM.

### Estructuras de Datos Eficientes en Memoria

La clave es usar los tipos de datos más pequeños posibles y campos de bits.

**Estructura de Bloques:**
Un solo bloque no necesita su propia estructura. En su lugar, un chunk estará compuesto por arrays de datos de bloques. Para un mundo simple, solo se necesita un ID (`uint16_t`) y metadatos (`4 bits`).

**Estructura de Chunk:**
Un chunk es una columna de 16x384x16 bloques. Deberíamos adoptar el sistema de "secciones de chunk" de 16x16x16.

```c
// Representa una sección de 16x16x16 de un chunk
typedef struct ChunkSection {
    uint16_t block_ids[4096]; // 8 KB
    uint8_t metadata[2048];   // 2 KB, 4 bits por bloque
    uint16_t block_count;     // Optimización: número de bloques que no son aire
} ChunkSection;

// Representa una columna de chunk completa de 16x384x16
typedef struct Chunk {
    int32_t x, z;
    ChunkSection* sections[24]; // NULL si la sección es todo aire
    uint32_t last_accessed_tick; // Para la gestión de la caché
    uint8_t is_dirty;            // Flag para indicar si necesita guardarse
    struct Chunk* next;          // Para la lista enlazada del hash map
} Chunk;
```
*   Una `ChunkSection` solo se asigna si contiene bloques que no son de aire, lo que ahorra una enorme cantidad de memoria.

### Gestión de Caché de Chunks

No se puede mantener todo el mundo en RAM. La solución es una **caché LRU (Least Recently Used)**.

1.  **Estructura de Datos:** Un hash map es ideal para gestionar los chunks cargados.
2.  **Carga:** Cuando un jugador necesita un chunk que no está en el mapa, el servidor lo lee del disco.
3.  **Descarga (Parte LRU):**
    *   El servidor debe tener un límite de chunks en memoria (ej., `MAX_LOADED_CHUNKS = 256`).
    *   Periódicamente, una función busca el chunk con el `last_accessed_tick` más antiguo.
    *   Si el chunk `is_dirty`, se guarda en el disco.
    *   Luego se libera la memoria del chunk y se elimina del mapa.

### Formato de Archivo de Baja Sobrecarga

Un formato binario personalizado y simple es más eficiente que el NBT estándar.

**Estructura de Archivo:** `world/chunks/r.X.Z.ucdat` (un "archivo de región" que contiene una cuadrícula de 32x32 chunks).

**Formato de Datos del Chunk:**
1.  **Cabecera:** `uint32_t data_length;` // Longitud de los datos del chunk comprimidos.
2.  **Datos (Comprimidos):**
    *   Usar un algoritmo de compresión rápido como `zlib`.
    *   Los datos a comprimir serían una serialización simple del chunk: una máscara de bits para las secciones no nulas, seguida de los datos de cada sección.

## 2. Datos de Jugador Persistentes

Los datos del jugador (posición, inventario) deben guardarse y recargarse.

### Estructura de Inventario Minimalista

```c
// Representa un slot en el inventario
typedef struct Slot {
    uint16_t item_id;
    uint8_t count;
} Slot; // 3 bytes por slot

// Representa un inventario completo
typedef struct Inventory {
    Slot main[36];
    Slot armor[4];
    Slot offhand;
} Inventory; // ~123 bytes
```

### Formato de Archivo de Datos del Jugador

**Estructura de Archivo:** `world/players/nombre_jugador.ucdat`

**Contenido del Archivo:** Un volcado binario directo de los datos esenciales del jugador.

```c
// Estructura que representa el formato exacto en disco
typedef struct PlayerDataFile {
    double x, y, z;
    float yaw, pitch;
    uint8_t health, hunger;
    Inventory inventory;
} PlayerDataFile;
```

**Guardado y Carga:**
*   **Al Desconectar:** Copiar datos de `player_t` a `PlayerDataFile` y escribir la estructura directamente al archivo con `fwrite()`.
*   **Al Iniciar Sesión:** Leer el archivo directamente en una estructura `PlayerDataFile` con `fread()` y copiar los datos al nuevo objeto `player_t`.

Este enfoque es increíblemente rápido y no tiene sobrecarga de análisis (parsing).

## 3. Sistema de Entidades Eficiente

Las entidades (mobs, ítems) pueden consumir rápidamente CPU y RAM.

### Estructuras de Datos

Usa una única estructura de entidad genérica con una `union` para datos específicos del tipo.

```c
typedef enum EntityType { ENTITY_DROPPED_ITEM, ENTITY_PIG } EntityType;

typedef struct { uint16_t item_id; uint8_t count; } DroppedItemData;
typedef struct { uint8_t saddle; } PigData;

typedef struct Entity {
    EntityType type;
    double x, y, z;
    union {
        DroppedItemData dropped_item;
        PigData pig;
    } data;
    struct Entity* next;
} Entity;
```

### Estrategias de Gestión y Rendimiento

1.  **Rango de Activación de Entidades:** No procesar la IA o la física para entidades que están lejos de cualquier jugador. Esta es la optimización más importante.
2.  **Desaparición (Despawning) Agresiva:** Para evitar que el mundo se llene, elimina las entidades que no son necesarias. Los mobs hostiles desaparecen si están fuera del rango de activación, y los ítems caídos desaparecen después de 5 minutos.
3.  **IA Simplificada:** Evita la búsqueda de caminos compleja. La IA de los mobs puede ser una máquina de estados muy simple (ej., `INACTIVO` -> `PERSIGUIENDO` en línea recta).

## 4. Principios Generales para el Desarrollo en C de Bajos Recursos

1.  **Evita la Asignación Dinámica de Memoria en el Bucle Principal:** Nunca llames a `malloc` en una función que se ejecuta en cada tick. Pre-asigna memoria al inicio o usa arrays de tamaño fijo y pools de memoria.
2.  **Usa los Tipos de Datos Más Pequeños Posibles:** Usa `uint8_t` en lugar de `int` si el valor nunca superará 255.
3.  **Prefiere la Asignación en la Pila (Stack):** Para datos temporales, alócalos en la pila (ej., `char buffer[1024];`). Es más rápido y se limpia automáticamente.
4.  **Usa Matemáticas de Enteros Siempre que sea Posible:** La aritmética de punto flotante es significativamente más lenta que la de enteros.
5.  **Minimiza `memcpy` y `memset`:** Copiar grandes bloques de memoria con frecuencia puede ser un cuello de botella.
6.  **Realiza Perfiles de tu Código (Profiling):** No adivines dónde están los cuellos de botella. Usa un profiler (como `gprof`) para encontrar las funciones que consumen más tiempo de CPU y optimiza esas.
