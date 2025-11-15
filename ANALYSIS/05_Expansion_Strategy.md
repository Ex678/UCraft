# 5. Expansion Strategy

Expanding Ucraft into a server resembling a vanilla experience is a monumental task. The key is to approach it incrementally, building upon the existing foundation in a logical order.

### Phase 1: Foundational Changes - The World

Before adding new features, the core architecture needs to be expanded from a temporary minigame arena to a persistent world.

1.  **Persistent World Representation:**
    *   **Problem:** The current "world" is just a temporary bitmask for the TNT Run arena held in memory.
    *   **Solution:**
        *   Define a `Chunk` struct that can hold a 16x16x384 block area, with each block having an ID and state.
        *   Create a `World` structure that manages a collection of `Chunk` objects, likely using a hash map for efficient lookup by coordinates.

2.  **Chunk Storage:**
    *   **Problem:** The world is not saved to disk.
    *   **Solution:** Implement a chunk saving/loading system. The standard format is NBT (Named Binary Tag). You would need to either write or integrate an NBT library. A simpler custom binary format could be used as a first step.

3.  **Basic World Generation:**
    *   **Problem:** The world is empty except for the arena.
    *   **Solution:** Implement a simple super-flat world generator. When a new chunk is needed, generate a flat plane of grass, dirt, and stone. More advanced procedural generation (e.g., using Perlin noise) is a much later step.

4.  **Block Interaction:**
    *   **Problem:** Players cannot break or place blocks.
    *   **Solution:**
        *   Implement the `PlayC2S_player_action` packet handler to receive block break/place events.
        *   Add logic to modify the block data in your `Chunk` structures.
        *   Broadcast `PlayS2C_block_update` packets to all nearby players to inform them of the change.

### Phase 2: Core Gameplay Loop

Once you have a persistent, modifiable world, you can add core survival mechanics.

5.  **Inventory System:**
    *   **Problem:** Players have no inventory.
    *   **Solution:**
        *   Add an `Inventory` structure to the `player_t` object.
        *   Implement the inventory-related packets (`PlayC2S_container_click`, `PlayC2S_set_carried_item`, etc.).
        *   When a block is broken, create a "dropped item" entity.

6.  **Entities and Physics:**
    *   **Problem:** The server only tracks players as entities.
    *   **Solution:**
        *   Create a generic `Entity` base structure with common properties (position, velocity, type).
        *   Create a global list to manage all active entities.
        *   Implement a basic physics loop: once per tick, apply gravity and check for simple block collisions for all non-player entities.

7.  **Basic Mobs:**
    *   **Problem:** The world is empty of life.
    *   **Solution:**
        *   Start with a simple passive mob, like a pig.
        *   Implement a basic AI using a state machine (e.g., states: `WANDERING`, `IDLE`).
        *   Use the appropriate packets to spawn and update mobs on the client.

### Phase 3: Advanced Features

8.  **Crafting:**
    *   **Problem:** No crafting system exists.
    *   **Solution:**
        *   Define crafting recipes in a data structure.
        *   Implement the crafting-related packets to check player input against the recipe book and update their inventory with the result.

9.  **Health and Combat:**
    *   **Problem:** Players are invincible and cannot interact with mobs.
    *   **Solution:**
        *   Add `health` and `hunger` fields to the `player_t` struct.
        *   Implement damage logic (e.g., fall damage, mob attacks).
        *   Use the `PlayS2C_set_health` packet to update the player's client-side health and hunger bars.
