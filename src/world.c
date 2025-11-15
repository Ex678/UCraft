#include "world.h"
#include "log.h"
#include "wrapper.h"
#include "blocks/blocks.h"

#define CHUNK_CACHE_SIZE 256
static Chunk* chunk_cache[CHUNK_CACHE_SIZE] = {0};

static uint32_t chunk_hash(int32_t x, int32_t z) {
    // A simple hashing function
    return (uint32_t)(x * 31 + z) % CHUNK_CACHE_SIZE;
}

static Chunk* world_generate_chunk(int32_t x, int32_t z) {
    Chunk* chunk = U_calloc(1, sizeof(Chunk));
    if (!chunk) return NULL;

    chunk->x = x;
    chunk->z = z;

    // Allocate the first section for our flat world
    chunk->sections[0] = U_calloc(1, sizeof(ChunkSection));
    if (!chunk->sections[0]) {
        U_free(chunk);
        return NULL;
    }

    ChunkSection* section = chunk->sections[0];
    section->block_count = 4096; // Full section

    for (int y = 0; y < 16; ++y) {
        for (int block_idx = 0; block_idx < 256; ++block_idx) {
            int i = y * 256 + block_idx;
            if (y == 0) {
                section->block_ids[i] = MINECRAFT_BEDROCK;
            } else if (y < 3) {
                section->block_ids[i] = MINECRAFT_DIRT;
            } else if (y == 3) {
                section->block_ids[i] = MINECRAFT_GRASS_BLOCK;
            } else {
                section->block_ids[i] = MINECRAFT_AIR;
                if (y == 4) section->block_count -= 256;
            }
        }
    }
    // As we only have blocks up to y=4, the block count is 4*256
    section->block_count = 4 * 256;


    return chunk;
}

Chunk* world_get_or_generate_chunk(int32_t x, int32_t z) {
    uint32_t index = chunk_hash(x, z);

    // Check cache first
    Chunk* current = chunk_cache[index];
    while (current) {
        if (current->x == x && current->z == z) {
            return current;
        }
        current = current->next;
    }

    // Not in cache, generate it
    Chunk* new_chunk = world_generate_chunk(x, z);
    if (!new_chunk) return NULL;

    // Add to cache
    new_chunk->next = chunk_cache[index];
    chunk_cache[index] = new_chunk;

    return new_chunk;
}

void world_set_block(int32_t x, int32_t y, int32_t z, uint16_t block_id) {
    // Convert world coordinates to chunk and in-chunk coordinates
    int32_t chunk_x = x >> 4; // x / 16
    int32_t chunk_z = z >> 4; // z / 16

    int32_t block_x = x & 0x0F; // x % 16
    int32_t block_y = y;
    int32_t block_z = z & 0x0F; // z % 16

    if (block_y < 0 || block_y >= 384) return; // Out of world height

    Chunk* chunk = world_get_or_generate_chunk(chunk_x, chunk_z);
    if (!chunk) return;

    int32_t section_idx = block_y >> 4; // y / 16
    int32_t in_section_y = block_y & 0x0F; // y % 16

    ChunkSection* section = chunk->sections[section_idx];
    if (!section) {
        // If we are setting a non-air block in an empty section, we must allocate it first.
        if (block_id != MINECRAFT_AIR) {
            section = U_calloc(1, sizeof(ChunkSection));
            if (!section) return;
            chunk->sections[section_idx] = section;
        } else {
            // Trying to set air in an already all-air section, do nothing.
            return;
        }
    }

    int block_index = in_section_y * 256 + block_z * 16 + block_x;

    // Update block count
    if (section->block_ids[block_index] != MINECRAFT_AIR && block_id == MINECRAFT_AIR) {
        section->block_count--;
    } else if (section->block_ids[block_index] == MINECRAFT_AIR && block_id != MINECRAFT_AIR) {
        section->block_count++;
    }

    section->block_ids[block_index] = block_id;
    chunk->is_dirty = 1;
}


int world_init() {
    printl(LOG_INFO, "World system initialized.\n");
    return 0;
}

void world_cleanup() {
    for (int i = 0; i < CHUNK_CACHE_SIZE; ++i) {
        Chunk* current = chunk_cache[i];
        while (current) {
            Chunk* next = current->next;
            for (int j = 0; j < 24; ++j) {
                if (current->sections[j]) {
                    U_free(current->sections[j]);
                }
            }
            U_free(current);
            current = next;
        }
    }
    printl(LOG_INFO, "World system cleaned up.\n");
}
