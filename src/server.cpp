// outbreak-server: a small server for matches between copies of this port. Two jobs: a lobby in lines of text (lobby.h), and then handing each
// packet of a match to its other players, unread, as the original's servers do. One thread, no files, nothing kept.
//
//   outbreak-server [--port 8653] [--listen 127.0.0.1] [--password WORD] [--delay MS] [--jitter MS]
//
// Without --listen only this computer can reach it; --listen 0.0.0.0: everybody who can reach this computer.
// --delay and --jitter are for tests: a match's packets are held back that long, and up to that much longer, as a real line does.
//
// Its lines. From a player: PONG; HELLO 2 id password name (password: - for none; no spaces); MAKE scenario difficulty; JOIN room; LEAVE; SET scenario difficulty; ME character ready; START; READY (he has
// left the title: from now on the connection carries packets). To him: HELLO 2; PING; ROOMS n and n times ROOM room scenario difficulty players name;
// SEAT seat players scenario difficulty room and for each PLAYER seat character ready id name; GO players seat scenario difficulty; SORRY why.
// Voices: before GO each player gets VOICE word; he may open a second connection and say VOICE word there: from then on it carries packets (voice.cpp),
// handed to the room's other connections of this kind with the speaker's seat written in.
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <ctime>
#include <deque>
#include <memory>
#include <random>
#include <string>
#include <vector>
#ifdef _WIN32
#define FD_SETSIZE 512
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
typedef SOCKET Sock;
#define CLOSE closesocket
#define NONE INVALID_SOCKET
static bool later() { return WSAGetLastError() == WSAEWOULDBLOCK; }
static void unblock(Sock s) { u_long on = 1; ioctlsocket(s, FIONBIO, &on); }
#else
#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <netinet/in.h>
#include <netdb.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Sock;
#define CLOSE close
#define NONE (-1)
static bool later() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR; }
static void unblock(Sock s) { fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); }
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

namespace {

constexpr size_t kMost = 1 << 18, kPlayers = 200;       // bytes a player may leave waiting; players at once
constexpr size_t kVoiceMost = 12000;                    // more than a second and a half of voices waiting: the newest are dropped
constexpr int kPerAddress = 16;                          // connections from one address (a player needs two)
constexpr int64_t kNoHello = 10000, kPing = 15000, kSilent = 60000;             // milliseconds: to say who he is; between PINGs; until he is given up
constexpr int kSeats = 4, kLobbyHead = 0x28;

struct Room;
struct Late { int64_t due; std::string bytes; };
struct Player {
    Sock s;
    std::deque<Late> late;                              // packets held back (--delay)
    std::string in, out, name, id, from;
    bool hello = false, ready = false, away = false;    // away: he has left the title, his bytes are packets
    int character = 0;
    Room *room = nullptr;
    std::string word;                                   // his for the voices
    uint32_t addr = 0;
    Player *voice = nullptr, *owner = nullptr;          // the connection with his voice; whose voice this one carries
    bool gone = false;
    int64_t since = 0, heard = 0, pinged = 0;           // when he came, when he last sent something, when he was last asked to
};
struct Room {
    int id, scenario, difficulty;
    bool match = false;
    std::vector<Player *> seat;                         // in the match's order; nullptr: he has left it
};
std::vector<std::unique_ptr<Player>> players;
std::vector<std::unique_ptr<Room>> rooms;
int next_id = 1;
std::string password;
int delay = 0, jitter = 0;                              // in milliseconds
bool again = false;                                     // the last of a room has left the title: what the others sent waits no longer

int64_t now_ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

void hand_on(Player &q, const std::string &from, size_t n) {
    if (!delay && !jitter) return void(q.out.append(from, 0, n));
    int64_t due = now_ms() + delay + (jitter ? rand() % (jitter + 1) : 0);
    if (!q.late.empty() && due < q.late.back().due) due = q.late.back().due;    // (the line keeps the order)
    q.late.push_back({due, from.substr(0, n)});
}

void note(const char *f, ...) {
    const time_t t = time(nullptr);
    char when[16];
    strftime(when, sizeof when, "%H:%M:%S ", localtime(&t));
    fputs(when, stdout);
    va_list a;
    va_start(a, f);
    vprintf(f, a);
    va_end(a);
    putchar('\n');
    fflush(stdout);
}

void give(Player &p, const char *f, ...) {
    char s[400];
    va_list a;
    va_start(a, f);
    int n = vsnprintf(s, sizeof s - 1, f, a);
    va_end(a);
    if (n > static_cast<int>(sizeof s) - 2) n = sizeof s - 2;
    p.out.append(s, static_cast<size_t>(n));
    p.out += '\n';
}

void tell_rooms(Player *only = nullptr) {               // those who are in no room see them
    int n = 0;
    for (const auto &r : rooms) n += !r->match;
    for (const auto &p : players) {
        if (p->gone || !p->hello || p->room || (only && p.get() != only)) continue;
        give(*p, "ROOMS %d", n);
        for (const auto &r : rooms)
            if (!r->match) give(*p, "ROOM %d %d %d %d %s", r->id, r->scenario, r->difficulty, static_cast<int>(r->seat.size()), r->seat[0]->name.c_str());
    }
}

void tell_seats(const Room &r) {
    const int n = static_cast<int>(r.seat.size());
    for (int i = 0; i < n; i++) {
        give(*r.seat[i], "SEAT %d %d %d %d %d", i, n, r.scenario, r.difficulty, r.id);
        for (int k = 0; k < n; k++) give(*r.seat[i], "PLAYER %d %d %d %s %s", k, r.seat[k]->character, r.seat[k]->ready, r.seat[k]->id.c_str(), r.seat[k]->name.c_str());
    }
}

void drop_room(const Room *r) {
    for (size_t i = 0; i < rooms.size(); i++)
        if (rooms[i].get() == r) {
            rooms.erase(rooms.begin() + static_cast<long>(i));
            return;
        }
}

void out_of_room(Player &p) {
    Room *r = p.room;
    if (!r) return;
    p.room = nullptr;
    p.ready = false;
    if (p.voice) p.voice->gone = true, p.voice->owner = nullptr, p.voice = nullptr;
    if (r->match) {                                     // (the others notice by themselves, as the game does)
        int left = 0;
        for (Player *&q : r->seat) {
            if (q == &p) q = nullptr;
            left += q != nullptr;
        }
        note("room %d: %s has left the match, %d there", r->id, p.name.c_str(), left);
        if (!left) drop_room(r);
        return;
    }
    for (size_t i = 0; i < r->seat.size(); i++)
        if (r->seat[i] == &p) r->seat.erase(r->seat.begin() + static_cast<long>(i--));
    if (r->seat.empty()) drop_room(r);
    else tell_seats(*r);
    tell_rooms();
}

bool taken(const Room &r, int character, const Player *but) {
    for (const Player *q : r.seat)
        if (q != but && q->character == character) return true;
    return false;
}

void sit(Player &p, Room &r) {
    p.room = &r;
    p.ready = false;
    r.seat.push_back(&p);
    for (int c = 0; taken(r, p.character, &p) && c < 8; c++) p.character = c;
    tell_seats(r);
    tell_rooms();
}

bool in(int v, int lo, int hi) { return v >= lo && v <= hi; }

void hears(Player &p, const std::string &s) {
    int a = 0, b = 0;
    Room *r = p.room;
    if (!p.hello && s.compare(0, 6, "VOICE ") == 0) {
        const std::string w = s.substr(6);
        for (const auto &q : players)
            if (!w.empty() && q->word == w && q->room && q->room->match) {
                if (q->voice) q->voice->gone = true, q->voice->owner = nullptr;         // (he has just switched it off and on)
                q->voice = &p, p.owner = q.get();
                return;
            }
        p.gone = true;
        return;
    }
    if (!p.hello) {
        int skip = 0;
        char id[8] = "", word[33] = "";
        if (sscanf(s.c_str(), "HELLO %d %7[A-Z0-9] %32s %n", &a, id, word, &skip) < 3 || a != 2 || !skip) {
            give(p, "SORRY This server and this game are of different versions.");
            p.gone = true;
            return;
        }
        if (!password.empty() && password != word) {
            note("%s: wrong password", p.from.c_str());
            give(p, strcmp(word, "-") ? "SORRY The password is wrong." : "SORRY This server wants a password.");
            p.gone = true;
            return;
        }
        p.name.clear();
        for (const char c : s.substr(static_cast<size_t>(skip)))
            if (static_cast<unsigned char>(c) >= 0x20 && c != 0x7f && p.name.size() < 15) p.name += c;
        if (p.name.empty()) p.name = "Player";
        p.id = id;
        p.hello = true;
        note("%s is %s", p.from.c_str(), p.name.c_str());
        give(p, "HELLO 2");
        tell_rooms(&p);
    } else if (r && r->match) {
        if (s == "READY") p.away = again = true;
    } else if (sscanf(s.c_str(), "MAKE %d %d", &a, &b) == 2) {
        if (r || !in(a, 0, 4) || !in(b, 0, 3)) return;
        rooms.push_back(std::make_unique<Room>());
        r = rooms.back().get();
        r->id = next_id++, r->scenario = a, r->difficulty = b;
        note("room %d: made by %s", r->id, p.name.c_str());
        sit(p, *r);
    } else if (sscanf(s.c_str(), "JOIN %d", &a) == 1) {
        if (r) return;
        for (const auto &q : rooms)
            if (q->id == a && !q->match && q->seat.size() < kSeats) return sit(p, *q);
        give(p, "SORRY This room is full, or it has begun.");
        tell_rooms(&p);
    } else if (s == "LEAVE") {
        out_of_room(p);
        tell_rooms(&p);
    } else if (sscanf(s.c_str(), "SET %d %d", &a, &b) == 2) {
        if (!r || r->seat[0] != &p || !in(a, 0, 4) || !in(b, 0, 3)) return;
        r->scenario = a, r->difficulty = b;
        for (Player *q : r->seat) q->ready = false;
        tell_seats(*r);
        tell_rooms();
    } else if (sscanf(s.c_str(), "ME %d %d", &a, &b) == 2) {
        if (!r || !in(a, 0, 7)) return;
        if (taken(*r, a, &p)) give(p, "SORRY Someone else plays this character already.");
        else p.character = a;
        p.ready = b != 0;
        tell_seats(*r);
    } else if (s == "START") {
        if (!r || r->seat[0] != &p) return;
        for (const Player *q : r->seat)
            if (q != &p && !q->ready) return give(p, "SORRY Not everyone is ready.");
        r->match = true;
        const int n = static_cast<int>(r->seat.size());
        for (Player *q : r->seat) {
            std::random_device dice;
            char w[40];
            snprintf(w, sizeof w, "%08x%08x%08x", dice(), dice(), dice());
            q->word = w;
            give(*q, "VOICE %s", w);
        }
        for (int i = 0; i < n; i++) give(*r->seat[i], "GO %d %d %d %d", n, i, r->scenario, r->difficulty);
        note("room %d: a match of %d begins", r->id, n);
        tell_rooms();
    }
}

// What a player has sent: lines, or packets (the first byte is the length; 0x28 begins one of the original lobby's, with its length in bytes 4 and 5).
void read_from(Player &p) {
    for (;;) {
        if (p.owner) {                                  // a voice: 2 bytes of length, then whose it is
            if (p.in.size() < 3) return;
            const size_t n = static_cast<uint8_t>(p.in[0]) | static_cast<size_t>(static_cast<uint8_t>(p.in[1])) << 8;
            if (n < 3 || n > 1000) return void(p.gone = true);
            if (p.in.size() < n) return;
            const Room *r = p.owner->room;
            for (size_t i = 0; r && i < r->seat.size(); i++)
                if (r->seat[i] == p.owner) p.in[2] = static_cast<char>(i);
            for (const Player *q : r ? r->seat : std::vector<Player *>())
                if (q && q != p.owner && q->voice && q->voice->out.size() + q->voice->late.size() * n < kVoiceMost) hand_on(*q->voice, p.in, n);
            p.in.erase(0, n);
        } else if (p.away) {
            if (!p.room) return p.in.clear();
            for (const Player *q : p.room->seat)        // until all are there the packets wait
                if (q && !q->away) return;
            if (p.in.size() < 2) return;
            const auto *d = reinterpret_cast<const uint8_t *>(p.in.data());
            size_t n = d[0];
            if (n == kLobbyHead) {
                if (p.in.size() < 6) return;
                n = static_cast<size_t>(d[4] << 8 | d[5]) + 12;
            }
            if (n < 2) {
                note("%s sends nonsense", p.name.c_str());
                p.gone = true;
                return;
            }
            if (p.in.size() < n) return;
            for (Player *q : p.room->seat)
                if (q && q != &p) hand_on(*q, p.in, n);
            p.in.erase(0, n);
        } else {
            const size_t e = p.in.find('\n');
            if (e == std::string::npos) {
                if (p.in.size() > 300) p.gone = true;
                return;
            }
            std::string s = p.in.substr(0, e);
            p.in.erase(0, e + 1);
            if (!s.empty() && s.back() == '\r') s.pop_back();
            hears(p, s);
            if (p.gone) return;
        }
    }
}

}

int main(int argc, char **argv) {
    int port = 8653;
    const char *address = "127.0.0.1";
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--port") && i + 1 < argc) port = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--listen") && i + 1 < argc) address = argv[++i];
        else if (!strcmp(argv[i], "--password") && i + 1 < argc) password = argv[++i];
        else if (!strcmp(argv[i], "--delay") && i + 1 < argc) delay = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--jitter") && i + 1 < argc) jitter = atoi(argv[++i]);
        else return fprintf(stderr, "usage: %s [--port 8653] [--listen 127.0.0.1] [--password WORD] [--delay MS] [--jitter MS]\n", argv[0]), 2;
    }
    if (password.size() > 32 || password.find(' ') != std::string::npos) return fprintf(stderr, "the password: at most 32 letters, no spaces\n"), 2;
#ifdef _WIN32
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    const Sock l = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in at;
    memset(&at, 0, sizeof at);
    at.sin_family = AF_INET;
    at.sin_port = htons(static_cast<uint16_t>(port));
    int yes = 1;
#ifndef _WIN32
    setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
#endif
    if (port < 1 || port > 65535 || inet_pton(AF_INET, address, &at.sin_addr) != 1 || bind(l, reinterpret_cast<sockaddr *>(&at), sizeof at) || listen(l, 16))
        return fprintf(stderr, "can't listen on %s:%d (is another server running?)\n", address, port), 1;
    unblock(l);
    note("outbreak-server on %s:%d; Ctrl+C ends it", address, port);
    if (!strcmp(address, "0.0.0.0")) {                  // what the others have to type
        char me[256] = "";
        bool found = false;
        addrinfo want = {}, *got = nullptr;
        want.ai_family = AF_INET;
        want.ai_socktype = SOCK_STREAM;
        if (gethostname(me, sizeof me - 1) == 0 && getaddrinfo(me, nullptr, &want, &got) == 0)
            for (const addrinfo *g = got; g; g = g->ai_next) {
                sockaddr_in in;
                char text[32] = "";
                memcpy(&in, g->ai_addr, sizeof in);
                inet_ntop(AF_INET, &in.sin_addr, text, sizeof text);
                if (strncmp(text, "127.", 4)) note("an address of this computer: %s", text), found = true;
            }
        if (got) freeaddrinfo(got);
        if (!found) note("this computer's address: the command ipconfig shows it (IPv4)");
        note(password.empty() ? "no password: whoever reaches this computer can join" : "with a password");
    }
    if (delay || jitter) note("test: packets are held back %d to %d ms", delay, delay + jitter);
    for (;;) {
        fd_set r, o;
        FD_ZERO(&r);
        FD_ZERO(&o);
        FD_SET(l, &r);
        Sock top = l;
        for (const auto &p : players) {
            if (p->in.size() < kMost) FD_SET(p->s, &r);
            if (!p->out.empty()) FD_SET(p->s, &o);
            if (p->s > top) top = p->s;
        }
        timeval t = {1, 0};
        if (again) t.tv_sec = 0;
        else if (delay || jitter) t.tv_sec = 0, t.tv_usec = 2000;
        again = false;
        if (select(static_cast<int>(top) + 1, &r, &o, nullptr, &t) < 0) continue;
        if (FD_ISSET(l, &r)) {
            sockaddr_in who;
            socklen_t n = sizeof who;
            const Sock s = accept(l, reinterpret_cast<sockaddr *>(&who), &n);
            int same = 0;
            for (const auto &p : players) same += p->addr == who.sin_addr.s_addr;
            if (s != NONE && (players.size() >= kPlayers || same >= kPerAddress)) CLOSE(s);
            else if (s != NONE) {
                char a[32] = "";
                inet_ntop(AF_INET, &who.sin_addr, a, sizeof a);
                unblock(s);
                setsockopt(s, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char *>(&yes), sizeof yes);
                setsockopt(s, SOL_SOCKET, SO_KEEPALIVE, reinterpret_cast<const char *>(&yes), sizeof yes);
                players.push_back(std::make_unique<Player>());
                players.back()->s = s;
                players.back()->from = a;
                players.back()->addr = who.sin_addr.s_addr;
                players.back()->since = players.back()->heard = now_ms();
                FD_CLR(s, &r);
            }
        }
        for (size_t i = 0; i < players.size(); i++) {
            Player &p = *players[i];
            if (!FD_ISSET(p.s, &r)) continue;
            char b[4096];
            const int n = static_cast<int>(recv(p.s, b, sizeof b, 0));
            if (n > 0) p.in.append(b, static_cast<size_t>(n)), p.heard = now_ms();
            else if (n == 0 || !later()) p.gone = true;
        }
        for (size_t i = 0; i < players.size(); i++)
            if (!players[i]->gone) read_from(*players[i]);
        const int64_t now = now_ms();
        for (const auto &p : players) {                 // who says nothing (a match has the game's own way of noticing)
            if (p->owner) continue;
            if (!p->hello) p->gone |= now - p->since > kNoHello;
            else if (p->away) continue;
            else if (now - p->heard > kSilent) p->gone = true;
            else if (now - p->heard > kPing && now - p->pinged > kPing) p->pinged = now, give(*p, "PING");
        }
        for (const auto &p : players) {
            for (const int64_t t0 = p->late.empty() ? 0 : now_ms(); !p->late.empty() && p->late.front().due <= t0; p->late.pop_front()) p->out += p->late.front().bytes;
            while (!p->out.empty()) {
                const int n = static_cast<int>(send(p->s, p->out.data(), static_cast<int>(p->out.size()), MSG_NOSIGNAL));
                if (n <= 0) {
                    if (!later()) p->gone = true;
                    break;
                }
                p->out.erase(0, static_cast<size_t>(n));
            }
            if (p->out.size() > kMost) {
                note("%s doesn't take what comes: dropped", p->name.c_str());
                p->gone = true;
            }
        }
        for (size_t i = 0; i < players.size(); i++) {
            if (!players[i]->gone) continue;
            if (players[i]->owner) players[i]->owner->voice = nullptr;
            out_of_room(*players[i]);
            if (players[i]->hello) note("%s has gone", players[i]->name.c_str());
            CLOSE(players[i]->s);
            players.erase(players.begin() + static_cast<long>(i--));
        }
    }
}
