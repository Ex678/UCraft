# 6. Low-Resource Expansion Guide

This guide provides detailed technical strategies for expanding UCraft into a more feature-rich server while adhering to its core principle of minimal resource consumption.

## 1. The Persistent World

The biggest challenge is moving from a temporary in-memory arena to a persistent world that is saved to disk, without using vast amounts of RAM.

### Memory-Efficient Data Structures

The key is to use the smallest possible data types and bit-fields.

**Block Structure:**
A single block does not need its own struct. Instead, a chunk will be composed of arrays holding block data. For a simple world (like early Minecraft), you only need two pieces of information per block: its type and its metadata (e.g., for wool color or stair direction).

*   **Block ID Array:** A `uint16_t` is sufficient to hold all modern block IDs. A chunk section (16x16x16 blocks, or 4096 blocks) would therefore need a `uint16_t block_ids[4096];` array (8 KB).
*   **Block Metadata Array:** Metadata is typically 4 bits per block. We can pack two blocks' metadata into a single byte. A chunk section would need a `uint8_t metadata[2048];` array (2 KB).

**Chunk Structure:**
A chunk is a 16x384x16 column of blocks. In modern Minecraft, these are broken into 16x16x16 "chunk sections" to avoid rendering/loading empty space. We should adopt this.

```c
// Represents a 16x16x16 section of a chunk
typedef struct ChunkSection {
    uint16_t block_ids[4096]; // 8 KB
    uint8_t metadata[2048];   // 2 KB
    uint16_t block_count;     // Number of non-air blocks, for optimization
} ChunkSection;

// Represents a full 16x384x16 chunk column
typedef struct Chunk {
    int32_t x;
    int32_t z;
    ChunkSection* sections[24]; // 24 sections for a 384 block height. NULL if section is all air.
    uint32_t last_accessed_tick; // For cache management
    uint8_t is_dirty;            // Flag to indicate if it needs saving
    struct Chunk* next;          // For the hash map linked list
} Chunk;
```
*   A `ChunkSection` only needs to be allocated if it contains non-air blocks. This saves a tremendous amount of memory. A completely empty chunk would only be the size of the `Chunk` struct itself. A full chunk would be `24 * (8KB + 2KB) = 240KB`.

### Chunk Cache Management

You cannot hold the entire world in RAM. The solution is a **Least Recently Used (LRU) cache**.

1.  **Data Structure:** A hash map is ideal for managing loaded chunks. The key would be the chunk's X/Z coordinates, and the value would be a pointer to the `Chunk` struct. The hash map would resolve collisions with a linked list (`Chunk* next`).
2.  **Loading:** When a player needs a chunk that isn't in the hash map, the server reads it from the disk, creates the `Chunk` struct, and adds it to the map.
3.  **Unloading (The LRU Part):**
    *   The server should have a maximum number of chunks it can hold in memory (e.g., `MAX_LOADED_CHUNKS = 256`).
    *   On a regular interval (e.g., every few seconds), a function iterates through all loaded chunks.
    *   It finds the chunk with the oldest `last_accessed_tick`.
    *   If that chunk `is_dirty`, it is saved to disk.
    *   The chunk's memory is then freed, and it is removed from the hash map.
    *   A player accessing a chunk updates its `last_accessed_tick` to the current `main_tick`, keeping it "alive" in the cache.

### Low-Overhead File Format

While Minecraft's NBT is standard, it's complex and has overhead. A simpler, custom binary format is far more efficient for a low-resource server.

**File Structure:** `world/chunks/r.X.Z.ucdat` (e.g., `r.0.1.ucdat` for region 0,1)

A "region" file would contain a 32x32 grid of chunks to avoid having millions of tiny files.

**Chunk Data Format:**
The goal is to write the data to disk in a format that is very close to its in-memory representation.

1.  **Header (for each chunk in the region file):**
    *   `uint32_t data_length;` // Length of the compressed chunk data that follows.
2.  **Data (Compressed):**
    *   Use a simple, fast compression algorithm like `zlib` on the `ChunkSection` data before writing it to disk.
    *   The data to compress would be a simple serialization of the chunk:
        *   A bitmask indicating which of the 24 `ChunkSection`s are not `NULL`.
        *   The data for each non-`NULL` `ChunkSection` written sequentially (`block_ids` array, then `metadata` array).

This approach ensures that loading a chunk is a fast operation (read, decompress, populate struct), and saving is also fast (serialize, compress, write).

## 2. Persistent Player Data

Player data (position, health, inventory) must be saved when a player disconnects and reloaded when they return.

### Minimalist Inventory Structure

We need a structure to hold items, but we must avoid waste.

```c
// Represents one slot in an inventory.
typedef struct Slot {
    uint16_t item_id; // The ID of the item/block.
    uint8_t count;    // The number of items in the stack (1-64).
    // Note: No need for NBT data for simple items. This can be expanded later if needed.
} Slot;

// Represents a full player inventory.
typedef struct Inventory {
    Slot main[36];      // Main 36-slot inventory.
    Slot armor[4];      // Head, chest, legs, feet.
    Slot offhand;       // Offhand slot.
    Slot crafting[4];   // 2x2 crafting grid.
} Inventory;
```
*   A `Slot` is only 3 bytes.
*   The entire `Inventory` struct is `(36 + 4 + 1 + 4) * 3 = 135` bytes. This is extremely small.
*   This structure should be added to the main `player_t` struct.

### Player Data File Format

Like with chunks, a simple, custom binary format is best.

**File Structure:** `world/players/playername.ucdat` (e.g., `steve.ucdat`)

**File Content:**
The file should be a direct binary dump of the player's essential data.

```c
// A structure representing the exact on-disk format for a player.
typedef struct PlayerDataFile {
    double x, y, z;
    float yaw, pitch;
    uint8_t health; // Assuming health is 0-20, a single byte is fine.
    uint8_t hunger; // Assuming hunger is 0-20.
    Inventory inventory;
} PlayerDataFile;
```

**Saving and Loading:**
*   **On Disconnect:**
    1.  Create an instance of `PlayerDataFile`.
    2.  Copy the relevant data from the `player_t` struct into it.
    3.  Open the corresponding `playername.ucdat` file in binary write mode (`"wb"`).
    4.  Write the entire `PlayerDataFile` struct to the file with a single `fwrite()` call.
*   **On Login (after authentication):**
    1.  Check if `world/players/playername.ucdat` exists.
    2.  If it exists, open it in binary read mode (`"rb"`).
    3.  Read the entire file contents into a `PlayerDataFile` struct with a single `fread()` call.
    4.  Copy the data from the struct back into the newly created `player_t` object.
    5.  If it doesn't exist (new player), initialize the `player_t` object with default values (spawn location, full health, empty inventory).

This direct memory-to-disk approach is incredibly fast and has zero parsing overhead, making it ideal for a low-resource environment.

## 3. Efficient Entity System

Entities (mobs, dropped items, projectiles) can quickly consume CPU and RAM if not handled carefully.

### Data Structures

Use a single, generic entity struct and a union for type-specific data. This avoids the overhead of polymorphism or complex object hierarchies.

```c
// Enum to identify the type of entity.
typedef enum EntityType {
    ENTITY_DROPPED_ITEM,
    ENTITY_PIG,
    ENTITY_ZOMBIE
} EntityType;

// Type-specific data.
typedef struct { uint16_t item_id; uint8_t count; } DroppedItemData;
typedef struct { uint8_t saddle; } PigData;
typedef struct { uint8_t is_baby; } ZombieData;

typedef struct Entity {
    EntityType type;
    double x, y, z;
    float yaw, pitch;
    // ... other common properties like velocity ...

    union {
        DroppedItemData dropped_item;
        PigData pig;
        ZombieData zombie;
    } data;

    struct Entity* next; // For linked list management
} Entity;
```
*   This approach keeps the memory footprint of each entity to a minimum, as it only allocates space for the largest member of the union.

### Management and Performance Strategies

1.  **Global Entity List:** Maintain a single linked list of all active entities, similar to the player list.
2.  **Entity Activation Range:** Do not process AI or physics for entities that are far away from all players.
    *   Define a `horizontal_activation_range` (e.g., 32 blocks) and a `vertical_activation_range` (e.g., 16 blocks).
    *   In the main server tick, before processing an entity's logic, loop through all players. If the entity is not within the activation range of *any* player, `continue` to the next entity.
    *   This is the single most important optimization for entity performance. An entity that isn't moving or thinking uses almost no CPU.
3.  **Aggressive Despawning:** To prevent the world from filling up with entities and consuming RAM, despawn them aggressively.
    *   **Hostile Mobs:** Despawn immediately if they are outside the activation range of all players for a short time (e.g., 10 seconds).
    *   **Passive Mobs:** Despawn if they are in a chunk that gets unloaded by the chunk cache.
    *   **Dropped Items:** Add a `spawn_tick` timestamp to the `DroppedItemData`. Despawn the item if `main_tick - spawn_tick` is greater than 5 minutes (6000 ticks).
4.  **Simplified AI:** Avoid complex pathfinding. Mob AI can be very simple state machines.
    *   **Example Zombie AI:**
        *   `State: IDLE`. If player is within 16 blocks, switch to `State: CHASING`.
        *   `State: CHASING`. Move in a straight line towards the player. If blocked by a wall, switch to `State: IDLE` for a moment before trying again.
        *   This avoids the CPU-intensive A* pathfinding algorithm used by vanilla servers.

## 4. General Principles for Low-Resource C Development

When adding any new feature, adhere to these rules to maintain performance and low resource usage.

1.  **Avoid Dynamic Allocation in the Main Loop:** Never call `malloc`, `calloc`, or `realloc` inside a function that runs every tick for every player or entity. Dynamic memory allocation is slow and can lead to memory fragmentation. Instead, pre-allocate memory at startup or use fixed-size arrays and memory pools. The existing `socketio` buffer management is a good example of this.
2.  **Use the Smallest Possible Data Types:** If a value will never exceed 255, use a `uint8_t`, not an `int`. Use `int16_t` instead of `int` where possible. Use bit-fields for boolean flags, as seen in the `player_t` struct.
3.  **Prefer Stack Allocation:** For temporary data needed only within a single function call, always allocate it on the stack (e.g., `char buffer[1024];`), not the heap (`malloc`). It's faster and automatically cleaned up.
4.  **Use Integer Math Where Possible:** Floating-point arithmetic (using `float` or `double`) is significantly slower than integer arithmetic, especially on systems without a dedicated Floating-Point Unit (FPU). Use fixed-point math if you need fractions but want to maintain performance.
5.  **Minimize `memcpy` and `memset`:** While fast, copying large blocks of memory frequently can still be a bottleneck. Design your data structures and algorithms to minimize the need for large data copies.
6.  **Profile Your Code:** Do not guess where bottlenecks are. If the server is running slow, use a profiler (like `gprof` on Linux) to find the exact functions that are consuming the most CPU time. Optimize what is actually slow, not what you think might be slow.
