#include <math.h>
#include <stdarg.h>

#include "game.h"
#include "log.h"
#include "s2c.h"
#include "wrapper.h"
#include "UCraft.h"
#include "blocks/blocks.h"

static gameData_t gameData;
// write a message to the chat
void printChatFormatted(char *fmt, ...)
{
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    PlayS2Csysmessage(buf, strnlen(buf, sizeof(buf)));
    va_end(args);
}
// ready every player
static void readyPlayers()
{
    player_t *currentPlayer = playerGetHead();
    size_t count = 0;
    while (currentPlayer != NULL)
    {
        currentPlayer->gamePlayerData.isSpectating = 0;
        currentPlayer->gamePlayerData.isPlaying = 1;
        currentPlayer->gamePlayerData.bx = 0;
        currentPlayer->gamePlayerData.bz = 0;
        currentPlayer->ability = ABILILTIES_CLEAR;
        currentPlayer->gamemode = 2;
        PlayS2Ctablist(currentPlayer, TABLIST_ACTION_GAMEMODE, currentPlayer->id);
        currentPlayer = currentPlayer->next;
        count++;
    }
    gameData.initalPlayers = count;
    gameData.players = count;
}
// update player count
static void updatePlayerCount()
{
    player_t *currentPlayer = playerGetHead();
    size_t count = 0;
    while (currentPlayer != NULL)
    {
        if (currentPlayer->gamePlayerData.isPlaying)
        {
            count++;
        }
        currentPlayer = currentPlayer->next;
    }
    gameData.players = count;
}
static void startGame(size_t playerCount)
{
    if (playerCount <= 1)
    {
        if ((main_tick % 500) == 0)
        {
            printChatFormatted("Not enough players, waiting for players");
        }
        gameData.startDelay = 1000;
        return;
    }
    if (gameData.isStarted == 0)
    {
        if (gameData.startDelay == 0)
        {
            gameData.startDelay = 1000;
            gameData.isStarted = 1;
            return;
        }
        if (gameData.startDelay == 500)
        {
            readyPlayers();
            // this will brodcast to all the players
            PlayS2Cpositionrotation(playerGetHead(), gameData.centerX, gameData.centerY + 2, gameData.centerZ);
        }
        if ((gameData.startDelay % 100) == 0)
        {
            printChatFormatted("Starting game in %lds", gameData.startDelay / 100);
        }
        gameData.startDelay--;
    }
    // check for a deadlock
    if ((gameData.players == 0) && gameData.initalPlayers)
    {
        printl(LOG_WARN, "deadlock, resting game state\n");
        printChatFormatted("§4Game is in an invalid state! Reseting!");
        gameData.isStarted = 0;
        gameData.initalPlayers = 0;
        gameData.players = 0;
        gameData.startDelay = 1000;
    }
}
static void resetPlayer(player_t *currentPlayer)
{
    currentPlayer->gamePlayerData.isPlaying = 0;
    currentPlayer->gamePlayerData.isSpectating = 1;
    currentPlayer->gamePlayerData.bx = 0;
    currentPlayer->gamePlayerData.bz = 0;
    currentPlayer->ability = ABILILTIES_FLYING;
    currentPlayer->gamemode = 3;
    PlayS2Ctablist(currentPlayer, TABLIST_ACTION_GAMEMODE, currentPlayer->id);
    PlayS2Cteleport(currentPlayer, gameData.centerX, gameData.centerY + 2, gameData.centerZ);
    currentPlayer->teleport = 1;
    updatePlayerCount();
}
// fired when the server is about to start
void gamePreload()
{
    gameData.startDelay = 1000;
}
// fired when a player joins the server and the chunks are loaded
void gameChunkLoaded(player_t *currentPlayer)
{
    currentPlayer->gamePlayerData.isSpectating = 1;
    currentPlayer->ability = ABILILTIES_CAN_FLY | ABILILTIES_FLYING;
}
// fired when a player leaves
void gamePlayerLeft(player_t *currentPlayer)
{
    memset(&currentPlayer->gamePlayerData, 0, sizeof(currentPlayer->gamePlayerData));
    updatePlayerCount();
}
// fired every tick in the global context
// NOTE: this will run even if there are no players so be careful when sending packets
void gameGlobalTick()
{
    size_t playerCount = 0;
    if ((playerCount = playerGetInGameCount()) == 0)
    {
        return;
    }
    startGame(playerCount);
}
// fired every tick in the global context for the current player
void gamePlayerGlobalTick(player_t *currentPlayer)
{
    // check the player if they go too far from the arena
    int32_t maxDistance = GAME_RADIUS + 10;
    if (currentPlayer->x > maxDistance || currentPlayer->x < -maxDistance || currentPlayer->y > maxDistance || currentPlayer->y < -maxDistance || currentPlayer->z > maxDistance || currentPlayer->z < -maxDistance)
    {
        resetPlayer(currentPlayer);
    }
    // Game is started
    if (gameData.isStarted)
    {
        // check the player count in game
        if (gameData.players == 1 && gameData.initalPlayers > 0)
        {

            if (currentPlayer->gamePlayerData.isPlaying)
            {
                printChatFormatted("§a%s §ehas won the game!", currentPlayer->name);
                gameData.isStarted = 0;
                gameData.initalPlayers = 0;
                gameData.players = 0;
                currentPlayer->gamePlayerData.isPlaying = 0;
                currentPlayer->gamePlayerData.isSpectating = 1;
                currentPlayer->gamePlayerData.bx = 0;
                currentPlayer->gamePlayerData.bz = 0;
                currentPlayer->ability = ABILILTIES_CAN_FLY | ABILILTIES_FLYING;
                currentPlayer->gamemode = 3;
                PlayS2Ctablist(currentPlayer, TABLIST_ACTION_GAMEMODE, currentPlayer->id);
            }
            return;
        }
        if (currentPlayer->gamePlayerData.isPlaying)
        {
            // check if the player fell down
            if (currentPlayer->y < gameData.centerY - 4)
            {
                resetPlayer(currentPlayer);
                printChatFormatted("§a%s §ffell down (%ld/%ld)", currentPlayer->name, gameData.players, gameData.initalPlayers);
            }
        }
    }
}

// fired in local context
void gamePlayerLocalTick(player_t *currentPlayer)
{
}