// The port's own lobby, the player's side (lobby.h). It speaks in lines of text with the server until a match begins; then the same connection is
// the match's, and the game's own code (decomp main/netmatch.c, netsess.c) uses it: the server hands each packet to the others, unread.
#include "lobby.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern "C" {
#include "log.h"
#include "net.h"
#include "pcport.h"
extern uint8_t D_00306590[];            // Options (options.h): 0: at the title; 0x32: online
extern uint8_t D_002F88B0[0x30];        // how the game is started (decomp game/setup.c)
extern uint8_t D_002F88D1[];
extern int8_t D_0031F840[2];            // how many consoles, which we are (decomp main/netmatch.c)
extern int32_t D_0031E814;              // the connection
int32_t func_0034B0C0(int32_t scenario);        // a scenario's file number
void func_001C78B0();                           // sets the game's sockets up (decomp main/netsock.c)
Lobby lobby;
}

static int conn = -1;
static char line[512];                  // the server's, as far as it has come
static int have;
static char my_name[LOBBY_NAME * 4 + 1];
static bool begins;                     // the server has said "go": the title is to hand over

static void __attribute__((format(printf, 1, 2))) tell(const char *f, ...) {
    char s[256];
    va_list a;
    va_start(a, f);
    int n = vsnprintf(s, sizeof s - 1, f, a);
    va_end(a);
    n = std::min(n, static_cast<int>(sizeof s) - 2);
    s[n++] = '\n';
    if (conn < 0 || !net_put(conn, s, n)) log_warn("lobby: \"%.*s\" couldn't be sent", n - 1, s);
}

static void off(const char *why) {
    if (conn >= 0) net_close(conn);
    conn = -1;
    have = 0;
    begins = false;
    lobby.stage = LOBBY_OFF;
    snprintf(lobby.said, sizeof lobby.said, "%s", why);
    if (*why) log_info("lobby: %s", why);
}

void lobby_connect(const char *host, int port, const char *name) {
    if (lobby.stage != LOBBY_OFF) return;
    lobby = Lobby{};
    snprintf(my_name, sizeof my_name, "%s", *name ? name : "Player");
    conn = net_open(host, static_cast<uint16_t>(port));
    if (conn < 0) return off("This address can't be reached. For now the port only talks to a server on this computer (127.0.0.1).");
    lobby.stage = LOBBY_CONNECTING;
}

void lobby_leave(void) {
    if (lobby.stage == LOBBY_SEATED) tell("LEAVE");
    else if (lobby.stage != LOBBY_OFF && lobby.stage != LOBBY_MATCH) off("");
}
void lobby_make(int scenario, int difficulty) { if (lobby.stage == LOBBY_LIST) tell("MAKE %d %d", scenario, difficulty); }
void lobby_join(int id) { if (lobby.stage == LOBBY_LIST) tell("JOIN %d", id); }
void lobby_set(int scenario, int difficulty) { if (lobby.stage == LOBBY_SEATED) tell("SET %d %d", scenario, difficulty); }
void lobby_me(int character, int ready) { if (lobby.stage == LOBBY_SEATED) tell("ME %d %d", character, ready); }
void lobby_start(void) { if (lobby.stage == LOBBY_SEATED) tell("START"); }
int lobby_at_title(void) { return D_00306590[0] == 0; }
int lobby_in_match(void) { return lobby.stage == LOBBY_MATCH; }

// "WORD number number ... rest": the numbers, and where the rest begins.
static const char *numbers(const char *p, int *v, int n) {
    for (int i = 0; i < n; i++) {
        char *e;
        v[i] = static_cast<int>(strtol(p, &e, 10));
        if (e == p) return nullptr;
        p = e;
    }
    return *p == ' ' ? p + 1 : p;
}

static void hears(const char *s) {
    int v[6];
    const char *r;
    auto is = [&](const char *w, int n) {
        const size_t k = strlen(w);
        return !strncmp(s, w, k) && (s[k] == ' ' || !s[k]) && (r = numbers(s + k, v, n));
    };
    if (is("HELLO", 1)) {
        if (v[0] != 1) return off("The server is of another version.");
        lobby.stage = LOBBY_LIST;
        lobby.rooms = 0;
    } else if (is("ROOMS", 1)) {
        lobby.stage = LOBBY_LIST;
        lobby.rooms = 0;
    } else if (is("ROOM", 4)) {
        if (lobby.rooms >= LOBBY_ROOMS) return;
        LobbyRoom &o = lobby.room[lobby.rooms++];
        o.id = v[0], o.scenario = v[1], o.difficulty = v[2], o.players = v[3];
        snprintf(o.name, sizeof o.name, "%s", r);
    } else if (is("SEAT", 5)) {
        lobby.stage = LOBBY_SEATED;
        lobby.me = v[0], lobby.seats = std::clamp(v[1], 0, static_cast<int>(LOBBY_SEATS)), lobby.scenario = v[2], lobby.difficulty = v[3], lobby.id = v[4];
        lobby.said[0] = 0;
    } else if (is("PLAYER", 3)) {
        if (v[0] < 0 || v[0] >= LOBBY_SEATS) return;
        LobbySeat &p = lobby.seat[v[0]];
        p.character = v[1], p.ready = v[2];
        snprintf(p.name, sizeof p.name, "%s", r);
    } else if (is("GO", 4)) {           // how many, which we are, the scenario, its difficulty
        lobby.seats = v[0], lobby.me = v[1], lobby.scenario = v[2], lobby.difficulty = v[3];
        if (v[0] < 1 || v[0] > LOBBY_SEATS || v[1] < 0 || v[1] >= v[0] || v[2] < 0 || v[2] > 4 || v[3] < 0 || v[3] > 3) return off("The server said something that makes no sense.");
        begins = true;
        lobby.stage = LOBBY_LEAVING_TITLE;
    } else if (!strncmp(s, "SORRY ", 6)) {
        snprintf(lobby.said, sizeof lobby.said, "%.190s", s + 6);
    } else {
        log_warn("lobby: \"%.80s\"?", s);
    }
}

void lobby_step(void) {
    if (lobby.stage == LOBBY_OFF || lobby.stage == LOBBY_MATCH) return;
    const int s = net_state(conn);
    if (s == NET_CONNECTING) return;
    if (s == NET_GONE) return off(lobby.stage == LOBBY_CONNECTING ? "Nobody answers there: is the server running?" : "The connection to the server is lost.");
    if (lobby.stage == LOBBY_CONNECTING && !have) {
        lobby.stage = LOBBY_LIST;
        tell("HELLO 1 %s", my_name);
    }
    char c;
    while (!begins && conn >= 0 && net_take(conn, &c, 1) == 1) {        // (one by one: after "GO" the bytes belong to the match)
        if (c == '\n') {
            line[have] = 0;
            have = 0;
            hears(line);
        } else if (have < static_cast<int>(sizeof line) - 1) {
            line[have++] = c;
        }
    }
    if (conn >= 0 && s == NET_OTHER_CLOSED) off("The server has closed the connection.");
}

// The title asks (decomp demo/title.c). What the original's lobby sets when it hands over (NETWK.BIN func_00599AE0).
int pc_online_start(void) {
    lobby_step();
    if (!begins) return 0;
    begins = false;
    func_001C78B0();
    memset(D_002F88B0, 0, 0x30);
    D_002F88B0[6] = static_cast<uint8_t>(lobby.scenario);
    D_002F88B0[3] = static_cast<uint8_t>(func_0034B0C0(lobby.scenario));
    D_002F88B0[2] = static_cast<uint8_t>(lobby.difficulty);
    D_002F88B0[8] = static_cast<uint8_t>(lobby.seat[lobby.me].character);
    D_002F88D1[0] = 0;
    D_0031F840[0] = static_cast<int8_t>(lobby.seats);
    D_0031F840[1] = static_cast<int8_t>(lobby.me);
    D_0031E814 = conn;
    tell("READY");
    lobby.stage = LOBBY_MATCH;
    log_info("lobby: a match of %d, we are number %d", lobby.seats, lobby.me);
    return 1;
}

void pc_online_end(void) {
    if (lobby.stage == LOBBY_MATCH) off("");
}
