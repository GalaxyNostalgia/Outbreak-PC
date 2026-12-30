/* The game's calls to its TCP/IP library, answered with the system's sockets (net.cpp). */
#ifndef NET_H
#define NET_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void net_call(uint32_t cmd, void *send, void *recv);    /* a call of decomp main/avetcp.c, in its buffer */
int net_may_reach(uint32_t addr);                       /* may the game's own code connect to this address (as the network has it)? Only to this computer */
/* The same connections for the port's own lobby (lobby.cpp), which hands its one over to the game. */
enum { NET_CONNECTING = 2, NET_UP = 4, NET_OTHER_CLOSED = 5, NET_GONE = -1 };
int net_open(const char *host, uint16_t port);          /* an address or a name the player typed; its number; -1: it can't be. 12 s without an answer: NET_GONE */
int net_state(int c);
int net_put(int c, const void *p, int n);               /* 1: all of it went, or will */
int net_take(int c, void *p, int most);                 /* how much has come */
void net_close(int c);
#ifdef __cplusplus
}
#endif
#endif
