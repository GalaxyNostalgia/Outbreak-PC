// The network, for the game's own code: on a PS2 a TCP/IP library runs on the I/O processor, and the game calls it over SIF RPC through a
// small wrapper of Capcom's (decomp main/avetcp.c; its sockets with the usual names are in main/netsock.c). Here those calls are answered with
// the system's sockets. Nothing of what is sent is touched: only the transport is ours.
//
// Every call is answered at once: sockets never block (the game asks for their state again and again, and rests in between).
//
// Who may be reached: the game's own code only this computer (net_may_reach); the port's lobby and voices whatever address the player typed (net_open),
// but not Obsrv: that waits for the user's and its staff's yes.
#include "net.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
typedef SOCKET Sock;
#define CLOSE closesocket
#define NONE INVALID_SOCKET
static int last_error() { return WSAGetLastError(); }
static bool in_progress(int e) { return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS; }
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Sock;
#define CLOSE close
#define NONE (-1)
static int last_error() { return errno; }
static bool in_progress(int e) { return e == EWOULDBLOCK || e == EAGAIN || e == EINPROGRESS; }
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

extern "C" {
#include "log.h"
#ifdef OUTBREAK_REMOTE
extern uint32_t pc_vblank_count;
int remote_on(void);
#endif
}

namespace {

// The wrapper's buffer (avetcp.c AveBuf).
struct Buf {
    int32_t arg[6];
    int32_t result;
    uint8_t data[0x400];
};
inline int16_t get16(const uint8_t *p) { int16_t v; memcpy(&v, p, 2); return v; }
inline uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
inline void put16(uint8_t *p, int v) { const int16_t s = static_cast<int16_t>(v); memcpy(p, &s, 2); }
inline void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }

// A connection's states, as the game tests them: 2 and 3 are on the way, 4 is there, 5: the other side has closed, -1: gone.
enum { CONNECTING = NET_CONNECTING, UP = NET_UP, OTHER_CLOSED = NET_OTHER_CLOSED, GONE = NET_GONE };

struct Lookup { std::atomic<int> found{0}; uint32_t addr = 0; };        // 1 found, -1 not; filled in by a thread of its own
struct Conn {
    bool used;
    Sock s;
    int state;
    uint8_t out[8192];                  // what the system hasn't taken yet (as much as the PS2's library: the match sends only while most of it is free)
    uint32_t nout;
    std::shared_ptr<Lookup> lookup;     // a name is being asked for: no socket yet
    uint16_t port;
    std::chrono::steady_clock::time_point since;        // when we began to connect
};
Conn conns[8];
bool started;
struct { bool used; int found; uint32_t addr; } names[4];      // look-ups: 1 found, -1 not

bool start() {
#ifdef _WIN32
    if (!started) {
        WSADATA w;
        if (WSAStartup(MAKEWORD(2, 2), &w)) return false;
    }
#endif
    return started = true;
}

Conn *conn(int i) { return i >= 0 && i < 8 && conns[i].used ? &conns[i] : nullptr; }

void drop(Conn &c) {
    if (c.used && c.s != NONE) CLOSE(c.s);
    c.used = false;
    c.s = NONE;
    c.lookup.reset();
    c.nout = 0;
}

bool ready(const Conn &c, bool write) {
    fd_set f, e;
    FD_ZERO(&f);
    FD_ZERO(&e);
    FD_SET(c.s, &f);
    FD_SET(c.s, &e);
    timeval t = {0, 0};
    return select(static_cast<int>(c.s) + 1, write ? nullptr : &f, write ? &f : nullptr, &e, &t) > 0;
}

void flush(Conn &c) {
    while (c.nout && c.state != GONE) {
        const int n = static_cast<int>(send(c.s, reinterpret_cast<const char *>(c.out), static_cast<int>(c.nout), MSG_NOSIGNAL));
        if (n <= 0) {
            if (!in_progress(last_error())) c.state = GONE;
            return;
        }
        c.nout -= static_cast<uint32_t>(n);
        memmove(c.out, c.out + n, c.nout);
    }
}

uint32_t waiting(const Conn &c) {
#ifdef _WIN32
    u_long n = 0;
    return ioctlsocket(c.s, FIONREAD, &n) ? 0 : n;
#else
    int n = 0;
    return ioctl(c.s, FIONREAD, &n) ? 0 : static_cast<uint32_t>(n);
#endif
}

bool dial(Conn &c, uint32_t addr, uint16_t port);
constexpr auto kPatience = std::chrono::seconds(12);    // for a name and a connection

void look(Conn &c) {
    if (c.state == CONNECTING && std::chrono::steady_clock::now() - c.since > kPatience) {
        log_warn("net: nobody has answered for 12 s");
        c.state = GONE;
        return;
    }
    if (c.lookup) {
        const int found = c.lookup->found;
        if (!found) return;
        const uint32_t addr = c.lookup->addr;
        c.lookup.reset();
        if (found < 0 || !dial(c, addr, c.port)) c.state = GONE;
        return;
    }
    if (c.state == CONNECTING && ready(c, true)) {
        int e = 0;
        socklen_t n = sizeof e;
        getsockopt(c.s, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>(&e), &n);
        c.state = e ? GONE : UP;
        if (e) log_warn("net: no connection (error %d)", e);
    }
    if (c.state == UP) {
        flush(c);
        if (waiting(c) == 0 && ready(c, false)) {       // something is there, but no bytes: the end
            char b;
            const int n = static_cast<int>(recv(c.s, &b, 1, MSG_PEEK));
            if (n == 0) c.state = OTHER_CLOSED;
            else if (n < 0 && !in_progress(last_error())) c.state = GONE;
        }
    }
}

int fresh() {                            // a free one, on its way
    for (int i = 0; i < 8; i++) {
        Conn &c = conns[i];
        if (c.used) continue;
        c.used = true;
        c.s = NONE;
        c.nout = 0;
        c.state = CONNECTING;
        c.since = std::chrono::steady_clock::now();
        return i;
    }
    return -1;
}

bool dial(Conn &c, uint32_t addr, uint16_t port) {      // both as the network has them
    const uint8_t *a = reinterpret_cast<const uint8_t *>(&addr);
    if (!start()) return false;
    c.s = socket(AF_INET, SOCK_STREAM, 0);
    if (c.s == NONE) return false;
#ifdef _WIN32
    u_long on = 1;
    ioctlsocket(c.s, FIONBIO, &on);
#else
    fcntl(c.s, F_SETFL, fcntl(c.s, F_GETFL, 0) | O_NONBLOCK);
#endif
    int yes = 1;
    setsockopt(c.s, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char *>(&yes), sizeof yes);
    sockaddr_in to;
    memset(&to, 0, sizeof to);
    to.sin_family = AF_INET;
    to.sin_port = port;
    memcpy(&to.sin_addr, &addr, 4);
    if (connect(c.s, reinterpret_cast<sockaddr *>(&to), sizeof to) == 0) c.state = UP;
    else if (!in_progress(last_error())) return false;
    log_info("net: connecting to %d.%d.%d.%d:%d", a[0], a[1], a[2], a[3], ntohs(port));
    return true;
}

int open_to(uint32_t addr, uint16_t port) {
    const int i = fresh();
    if (i < 0) return -1;
    if (dial(conns[i], addr, port)) return i;
    drop(conns[i]);
    return -1;
}

int look_up(const char *name) {
    for (int i = 0; i < 4; i++) {
        if (names[i].used) continue;
        names[i].used = true;
        names[i].found = -1;
        if (!start()) return i + 1;
        if (!strcmp(name, "localhost")) {       // (no other name is asked for: a question to a name server would leave this computer too)
            names[i].addr = htonl(0x7F000001);
            names[i].found = 1;
        } else {
            log_warn("net: \"%s\" isn't looked up: this build only talks to this computer", name);
        }
        return i + 1;
    }
    return -1;
}

int answer(uint32_t cmd, Buf &b) {
    uint8_t *d = b.data;
    Conn *c;
    switch (cmd) {
    case 0x07:                                  // connect: address, port
        if (!net_may_reach(get32(d))) {
            log_warn("net: the game's own code asked for %d.%d.%d.%d: not connecting", d[0], d[1], d[2], d[3]);
            return -1;
        }
        return open_to(get32(d), static_cast<uint16_t>(get16(d + 4)));
    case 0x0B:                                  // the end, at once
    case 0x16:
        if (!(c = conn(get16(d)))) return -1;
        flush(*c);
        drop(*c);
        return 0;
    case 0x0D:                                  // nothing more to say
        if (!(c = conn(get16(d)))) return -1;
        flush(*c);
        shutdown(c->s, 1);
        return 0;
    case 0x0F: {                                // state, room to send, bytes that wait
        if (!(c = conn(get16(d)))) return -1;
        look(*c);
        const uint32_t n = c->state == CONNECTING || c->state == GONE ? 0 : waiting(*c), room = static_cast<uint32_t>(sizeof c->out) - c->nout;
        put16(d + 2, c->state);
        put16(d + 6, static_cast<int>(room));
        put16(d + 8, static_cast<int>(n < 0x7FFF ? n : 0x7FFF));
        return 0;
    }
    case 0x10: {                                // send: all of it, or an error
        if (!(c = conn(get16(d)))) return -1;
        const int n = get16(d + 2);
        look(*c);
        if (n < 0 || (c->state != UP && c->state != OTHER_CLOSED) || c->nout + static_cast<uint32_t>(n) > sizeof c->out) return -1;
        memcpy(c->out + c->nout, d + 4, static_cast<size_t>(n));
        c->nout += static_cast<uint32_t>(n);
        flush(*c);
        return c->state == GONE ? -1 : 0;
    }
    case 0x13: {                                // take what has come
        if (!(c = conn(get16(d)))) return -1;
        const int n = static_cast<int>(recv(c->s, reinterpret_cast<char *>(d + 4), static_cast<int>(get16(d + 2)), 0));
        return n >= 0 ? n : in_progress(last_error()) ? 0 : -1;
    }
    case 0x25:                                  // the line: our address (twice), and that it is up
        put32(d, htonl(0x7F000001));
        put32(d + 4, htonl(0x7F000001));
        put16(d + 8, 4);
        return 0;
    case 0x3D:                                  // look up a name; its number
        return look_up(reinterpret_cast<const char *>(d));
    case 0x3E: {
        const int i = get16(d) - 1;
        if (i >= 0 && i < 4) names[i].used = false;
        return 0;
    }
    case 0x3F: {                                // the answer: 1 there it is, -2 not yet, -1 there is none
        const int i = get16(d) - 1;
        if (i < 0 || i >= 4 || !names[i].used) return -1;
        put32(d + 4, names[i].addr);
        return names[i].found;
    }
    default:                                    // modems, PPP, network cards: all is well
        return 0;
    }
}

}

// The game's rest between two questions, in lines of the screen (15,734 a second).
extern "C" void pc_rest(int lines) {
#ifdef _WIN32
    Sleep(static_cast<DWORD>(lines / 16 + 1));
#else
    usleep(static_cast<useconds_t>(lines) * 64);
#endif
}

extern "C" int net_open(const char *host, uint16_t port) {
    in_addr a;
    if (!strcmp(host, "localhost")) host = "127.0.0.1";
    if (inet_pton(AF_INET, host, &a) != 1) {            // a name: asked for on a thread of its own, it may take seconds
        const std::string name = host;
        std::string low = name;
        for (char &c : low) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
        if (name.empty() || low.find("obsrv") != std::string::npos || !start()) {
            log_warn("net: \"%s\" isn't asked for", host);
            return -1;
        }
        const int i = fresh();
        if (i < 0) return -1;
        auto l = std::make_shared<Lookup>();
        conns[i].lookup = l;
        conns[i].port = htons(port);
        std::thread([l, name] {
            addrinfo want = {}, *got = nullptr;
            want.ai_family = AF_INET;
            want.ai_socktype = SOCK_STREAM;
            if (getaddrinfo(name.c_str(), nullptr, &want, &got) == 0 && got) {
                sockaddr_in in;
                memcpy(&in, got->ai_addr, sizeof in);
                memcpy(&l->addr, &in.sin_addr, 4);
                l->found = 1;
            } else {
                l->found = -1;
            }
            if (got) freeaddrinfo(got);
        }).detach();
        return i;
    }
    uint32_t addr;
    memcpy(&addr, &a, 4);
    return open_to(addr, htons(port));
}
extern "C" int net_state(int i) {
    Conn *c = conn(i);
    if (!c) return GONE;
    look(*c);
    return c->state;
}
extern "C" int net_put(int i, const void *p, int n) {
    Conn *c = conn(i);
    if (!c || c->state != UP || n < 0 || c->nout + static_cast<uint32_t>(n) > sizeof c->out) return 0;
    memcpy(c->out + c->nout, p, static_cast<size_t>(n));
    c->nout += static_cast<uint32_t>(n);
    flush(*c);
    return c->state == UP;
}
extern "C" int net_take(int i, void *p, int most) {
    Conn *c = conn(i);
    if (!c || c->state == CONNECTING || c->state == GONE) return 0;
    const int n = static_cast<int>(recv(c->s, static_cast<char *>(p), most, 0));
    return n > 0 ? n : 0;
}
extern "C" void net_close(int i) {
    if (Conn *c = conn(i)) {
        flush(*c);
        drop(*c);
    }
}

// The match's clock (decomp main/netsess.c): on a PS2 a count of the screen's lines. In the player's test build (remote.c) it goes by the
// v-blanks, so that several copies of the game in step with each other can run as fast as they like.
extern "C" float pc_seconds() {
#ifdef OUTBREAK_REMOTE
    if (remote_on()) return static_cast<float>(pc_vblank_count) / 59.94f;
#endif
    using namespace std::chrono;
    static const steady_clock::time_point start = steady_clock::now();
    return duration_cast<duration<float>>(steady_clock::now() - start).count();
}

extern "C" int net_may_reach(uint32_t addr) { return (ntohl(addr) >> 24) == 127; }

extern "C" void net_call(uint32_t cmd, void *send, void *recv) {
    Buf &b = *static_cast<Buf *>(recv);
    if (send != recv) memcpy(recv, send, sizeof(Buf));
    b.result = answer(cmd, b);
}
