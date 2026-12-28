/* The game's calls to its TCP/IP library, answered with the system's sockets (net.cpp). */
#ifndef NET_H
#define NET_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void net_call(uint32_t cmd, void *send, void *recv);    /* a call of decomp main/avetcp.c, in its buffer */
int net_may_reach(uint32_t addr);                       /* may we connect to this address (as the network has it)? Only to this computer for now */
#ifdef __cplusplus
}
#endif
#endif
