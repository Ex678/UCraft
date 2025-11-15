#ifndef _WORLD_H
#define _WORLD_H

#include <stdint.h>

// Represents a 16x16x16 section of a chunk
typedef struct ChunkSection {
    uint16_t block_ids[4096]; // 8 KB
    uint8_t metadata[2048];   // 2 KB, 4 bits per block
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

// Function prototypes for world management
int world_init();
void world_cleanup();
Chunk* world_get_or_generate_chunk(int32_t x, int32_t z);
void world_set_block(int32_t x, int32_t y, int32_t z, uint16_t block_id);

#endif // _WORLD_H
