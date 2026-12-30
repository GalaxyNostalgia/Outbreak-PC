/* The port's own lobby: finding other players on a small server of our own (server.cpp) and starting a match with them (lobby.cpp).
   It is not the game's (NETWK.BIN, which talks to KDDI's or Obsrv's servers): only the match that follows is the original's. */
#ifndef LOBBY_H
#define LOBBY_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { LOBBY_PORT = 8653, LOBBY_NAME = 16, LOBBY_ID = 8, LOBBY_ROOMS = 64, LOBBY_SEATS = 4 };
enum { LOBBY_OFF, LOBBY_CONNECTING, LOBBY_LIST, LOBBY_SEATED, LOBBY_LEAVING_TITLE, LOBBY_MATCH };
typedef struct {
    int id, scenario, difficulty, players;
    char name[LOBBY_NAME];      /* of who made it */
} LobbyRoom;
typedef struct {
    char id[LOBBY_ID];                  /* six letters or digits */
    int character, ready;
    char name[LOBBY_NAME];
} LobbySeat;
typedef struct {
    int stage;
    int rooms, seats, me;               /* how many; which of the seats is ours (0 made the room and begins) */
    int id, scenario, difficulty;
    LobbyRoom room[LOBBY_ROOMS];
    LobbySeat seat[LOBBY_SEATS];
    char said[200];                     /* why something didn't work */
} Lobby;
extern Lobby lobby;
void lobby_connect(const char *address, const char *name, const char *password);        /* address: "1.2.3.4" or a name, ":port" if it isn't 8653; password: "" for none */
void lobby_leave(void);                 /* out of the room, or off the server */
void lobby_make(int scenario, int difficulty);
void lobby_join(int id);
void lobby_set(int scenario, int difficulty);
void lobby_me(int character, int ready);
void lobby_start(void);
void lobby_step(void);                  /* now and then: takes what the server says */
int lobby_at_title(void);               /* 1: nothing is being played: a match could begin */
int lobby_in_match(void);
int lobby_seated(void);                 /* 1: in a room, or in its match */
int lobby_begins(void);                 /* the server has begun a match: the title is to go on */
void lobby_vblank(void);
extern const char *const lobby_scenarios[5], *const lobby_difficulties[4], *const lobby_people[8];
#ifdef __cplusplus
}
#endif
#endif
