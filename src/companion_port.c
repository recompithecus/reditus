// The companion port's server: see companion_port.h and docs/companion-port.md.
#define _GNU_SOURCE  // struct ucred
#include "companion_port.h"
#include "companion_proto.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__linux__)
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>

enum { kMaxClients = 8, kMaxJobs = 32, kMaxEvents = 16 };

typedef struct Client {
  int fd;
  uint32_t gen;            // changes when the slot gets a new client
  uint8_t in[4 + kCompanionMaxMessage];
  size_t in_n;
  bool writes_unlocked;
  uint8_t topics;          // subscribed: 1 collectibles, 2 settings
  char *events[kMaxEvents];  // published messages waiting to be sent (oldest dropped)
  int event_n;
} Client;

typedef struct Job {
  bool used, done;
  int client;
  uint32_t gen;
  CompanionRequest req;
  uint32_t frame;
  char *reply;             // done: the JSON answer (malloc)
} Job;

static CompanionGame g_game;
static int g_listen = -1;
static char g_path[256];
static Client g_clients[kMaxClients];
static Job g_jobs[kMaxJobs];
// Recursive: a settings change answered in CompanionPort_Between publishes its event from
// inside it.
static pthread_mutex_t g_mu = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
static pthread_t g_thread;
static volatile bool g_stop;
static volatile int g_pending;

static void SendMsg(int fd, const char *json) {
  uint32_t n = (uint32_t)strlen(json);
  uint8_t hdr[4] = { (uint8_t)n, (uint8_t)(n >> 8), (uint8_t)(n >> 16), (uint8_t)(n >> 24) };
  if (send(fd, hdr, 4, MSG_NOSIGNAL) != 4 || send(fd, json, n, MSG_NOSIGNAL) != (ssize_t)n)
    shutdown(fd, SHUT_RDWR);
}

static void SendError(int fd, uint64_t id, const char *error) {
  char buf[160];
  snprintf(buf, sizeof(buf), "{\"type\":\"error\",\"id\":%llu,\"error\":\"%s\"}", (unsigned long long)id, error);
  SendMsg(fd, buf);
}

static void SendHello(int fd) {
  char buf[1024];
  snprintf(buf, sizeof(buf),
           "{\"type\":\"hello\",\"proto\":%d,\"runtime\":{\"name\":\"reditus\"},\"game\":%s,"
           "\"caps\":[\"read\",\"state\",\"subscribe\",\"settings\"%s%s],\"topics\":[\"collectibles\",\"settings\"],"
           "\"writes\":\"%s\",\"settings\":\"%s\","
           "\"limits\":{\"max_message\":%d,\"max_ranges\":%d,\"max_read_bytes\":%d,\"max_write_bytes\":%d,"
           "\"max_clients\":%d}}",
           kCompanionProto, g_game.game_json, g_game.settings_allowed ? ",\"settings.set\"" : "",
           g_game.writes_allowed ? ",\"write\"" : "", g_game.writes_allowed ? "locked" : "off",
           g_game.settings_allowed ? "on" : "read_only", kCompanionMaxMessage, kCompanionMaxRanges, kCompanionMaxRead,
           kCompanionMaxWrite, kMaxClients);
  SendMsg(fd, buf);
}

static void CloseClient(int i) {
  close(g_clients[i].fd);
  pthread_mutex_lock(&g_mu);
  g_clients[i].fd = -1;
  g_clients[i].gen++;
  g_clients[i].topics = 0;
  for (int e = 0; e < g_clients[i].event_n; e++)
    free(g_clients[i].events[e]);
  g_clients[i].event_n = 0;
  pthread_mutex_unlock(&g_mu);
}

static uint8_t TopicBit(const char *topic) {
  return !strcmp(topic, "collectibles") ? 1 : !strcmp(topic, "settings") ? 2 : 0;
}

void CompanionPort_Publish(const char *topic, const char *json) {
  uint8_t bit = TopicBit(topic);
  if (g_listen < 0 || !bit)
    return;
  size_t n = strlen(json) + strlen(topic) + 64;
  pthread_mutex_lock(&g_mu);
  for (int i = 0; i < kMaxClients; i++) {
    Client *c = &g_clients[i];
    if (c->fd < 0 || !(c->topics & bit))
      continue;
    char *m = malloc(n);
    if (!m)
      continue;
    snprintf(m, n, "{\"type\":\"event\",\"topic\":\"%s\",\"data\":%s}", topic, json);
    if (c->event_n == kMaxEvents) {
      free(c->events[0]);
      memmove(c->events, c->events + 1, sizeof(c->events[0]) * (kMaxEvents - 1));
      c->event_n--;
    }
    c->events[c->event_n++] = m;
  }
  pthread_mutex_unlock(&g_mu);
}

static bool PeerAllowed(int fd) {
  struct ucred cred;
  socklen_t len = sizeof(cred);
  return getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) == 0 && (cred.uid == getuid() || cred.uid == 0);
}

static void Enqueue(int ci, const CompanionRequest *req) {
  pthread_mutex_lock(&g_mu);
  for (int j = 0; j < kMaxJobs; j++) {
    if (!g_jobs[j].used) {
      g_jobs[j] = (Job){ .used = true, .client = ci, .gen = g_clients[ci].gen, .req = *req };
      g_pending++;
      pthread_mutex_unlock(&g_mu);
      return;
    }
  }
  pthread_mutex_unlock(&g_mu);
  SendError(g_clients[ci].fd, req->id, "busy");
}

// One whole message from client ci.
static void OnMessage(int ci, const char *json, size_t n) {
  static CompanionRequest req;
  CompanionProto_Parse(json, n, &req);
  if (req.type == kCompanionType_Bad) {
    SendError(g_clients[ci].fd, req.id, req.error);
    return;
  }
  if (req.type == kCompanionType_Subscribe) {
    char buf[128];
    snprintf(buf, sizeof(buf), "{\"type\":\"subscribe\",\"id\":%llu,\"ok\":true,\"topic\":\"%s\"}",
             (unsigned long long)req.id, req.topic);
    pthread_mutex_lock(&g_mu);
    g_clients[ci].topics |= TopicBit(req.topic);
    pthread_mutex_unlock(&g_mu);
    SendMsg(g_clients[ci].fd, buf);
    return;
  }
  if (req.type == kCompanionType_SettingsSet && !g_game.settings_allowed) {
    SendError(g_clients[ci].fd, req.id, "settings_locked");
    return;
  }
  if (req.type == kCompanionType_Write && !g_clients[ci].writes_unlocked) {
    SendError(g_clients[ci].fd, req.id, "writes_locked");
    return;
  }
  Enqueue(ci, &req);
}

static void ReadClient(int ci) {
  Client *c = &g_clients[ci];
  ssize_t got = recv(c->fd, c->in + c->in_n, sizeof(c->in) - c->in_n, 0);
  if (got <= 0) {
    CloseClient(ci);
    return;
  }
  c->in_n += (size_t)got;
  while (c->in_n >= 4) {
    uint32_t len = c->in[0] | c->in[1] << 8 | c->in[2] << 16 | (uint32_t)c->in[3] << 24;
    if (len > kCompanionMaxMessage) {
      SendError(c->fd, 0, "too_large");
      CloseClient(ci);
      return;
    }
    if (c->in_n < 4 + len)
      break;
    OnMessage(ci, (const char *)c->in + 4, len);
    memmove(c->in, c->in + 4 + len, c->in_n - 4 - len);
    c->in_n -= 4 + len;
  }
}

// Sends the finished answers (server thread).
static void SendDone(void) {
  pthread_mutex_lock(&g_mu);
  for (int j = 0; j < kMaxJobs; j++) {
    Job *job = &g_jobs[j];
    if (!job->used || !job->done)
      continue;
    Client *c = &g_clients[job->client];
    if (c->fd >= 0 && c->gen == job->gen) {
      if (job->req.type == kCompanionType_UnlockWrites && strstr(job->reply, "\"ok\":true"))
        c->writes_unlocked = true;
      SendMsg(c->fd, job->reply);
    }
    free(job->reply);
    job->used = false;
  }
  for (int i = 0; i < kMaxClients; i++) {
    Client *c = &g_clients[i];
    for (int e = 0; e < c->event_n; e++) {
      if (c->fd >= 0)
        SendMsg(c->fd, c->events[e]);
      free(c->events[e]);
    }
    c->event_n = 0;
  }
  pthread_mutex_unlock(&g_mu);
}

static void *ServerMain(void *arg) {
  while (!g_stop) {
    struct pollfd p[1 + kMaxClients];
    int n = 0;
    p[n++] = (struct pollfd){ g_listen, POLLIN, 0 };
    for (int i = 0; i < kMaxClients; i++)
      p[n++] = (struct pollfd){ g_clients[i].fd, POLLIN, 0 };
    int r = poll(p, (nfds_t)n, g_pending ? 1 : 20);
    if (r < 0 && errno != EINTR)
      break;
    if (p[0].revents & POLLIN) {
      int fd = accept(g_listen, NULL, NULL);
      int slot = -1;
      for (int i = 0; i < kMaxClients && slot < 0; i++)
        if (g_clients[i].fd < 0)
          slot = i;
      if (fd >= 0 && (slot < 0 || !PeerAllowed(fd))) {
        close(fd);
      } else if (fd >= 0) {
        g_clients[slot].fd = fd;
        g_clients[slot].in_n = 0;
        g_clients[slot].writes_unlocked = false;
        SendHello(fd);
      }
    }
    for (int i = 0; i < kMaxClients; i++)
      if (g_clients[i].fd >= 0 && (p[1 + i].revents & (POLLIN | POLLHUP | POLLERR)))
        ReadClient(i);
    SendDone();
  }
  return NULL;
}

bool CompanionPort_Start(const CompanionGame *game, const char *path) {
  g_game = *game;
  for (int i = 0; i < kMaxClients; i++)
    g_clients[i].fd = -1;
  struct sockaddr_un a = { .sun_family = AF_UNIX };
  if (strlen(path) >= sizeof(a.sun_path) || strlen(path) >= sizeof(g_path)) {
    fprintf(stderr, "companion: socket path too long: %s\n", path);
    return false;
  }
  strcpy(a.sun_path, path);
  strcpy(g_path, path);
  g_listen = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  unlink(path);  // a socket file left by an earlier run
  mode_t old = umask(0077);
  bool ok = g_listen >= 0 && bind(g_listen, (struct sockaddr *)&a, sizeof(a)) == 0 && listen(g_listen, 4) == 0;
  umask(old);
  if (!ok || pthread_create(&g_thread, NULL, &ServerMain, NULL) != 0) {
    fprintf(stderr, "companion: cannot listen on %s: %s\n", path, strerror(errno));
    if (g_listen >= 0)
      close(g_listen);
    g_listen = -1;
    return false;
  }
  fprintf(stderr, "companion: listening on %s (writes %s)\n", path, game->writes_allowed ? "allowed after unlock" : "off");
  return true;
}

bool CompanionPort_Pending(void) {
  return g_pending > 0;
}

static char *ReadReply(const Job *job) {
  const CompanionRequest *r = &job->req;
  size_t cap = 256 + (size_t)r->count * 48;
  for (int i = 0; i < r->count; i++)
    cap += 4 * ((r->range[i].len + 2) / 3);
  char *out = malloc(cap), *p = out;
  static uint8_t buf[kCompanionMaxRead];
  if (!out)
    return NULL;
  p += sprintf(p, "{\"type\":\"read\",\"id\":%llu,\"frame\":%u,\"results\":[", (unsigned long long)r->id, job->frame);
  for (int i = 0; i < r->count; i++) {
    if (i)
      *p++ = ',';
    if (g_game.read(r->range[i].addr, buf, r->range[i].len)) {
      p += sprintf(p, "{\"ok\":true,\"data\":\"");
      p += CompanionProto_Base64Encode(buf, r->range[i].len, p);
      p += sprintf(p, "\"}");
    } else {
      p += sprintf(p, "{\"ok\":false,\"error\":\"unmapped\"}");
    }
  }
  sprintf(p, "]}");
  return out;
}

static char *SettingsReply(const Job *job) {
  const CompanionRequest *r = &job->req;
  enum { kCap = 32768 };
  char *out = malloc(kCap), *body = malloc(kCap);
  if (!out || !body) {
    free(out), free(body);
    return NULL;
  }
  unsigned long long id = (unsigned long long)r->id;
  if (r->type == kCompanionType_SettingsList) {
    size_t n = g_game.settings_list(body, kCap - 128);
    snprintf(out, kCap, "{\"type\":\"settings.list\",\"id\":%llu,\"settings\":%s}", id, n ? body : "[]");
  } else if (r->type == kCompanionType_SettingsGet) {
    size_t n = g_game.settings_get(r->key[0] ? r->key : NULL, body, kCap - 128);
    if (n)
      snprintf(out, kCap, "{\"type\":\"settings.get\",\"id\":%llu,\"values\":%s}", id, body);
    else
      snprintf(out, kCap, "{\"type\":\"error\",\"id\":%llu,\"error\":\"unknown_key\"}", id);
  } else {
    const char *why = "";
    if (g_game.settings_set(r->key, r->value, &why) && g_game.settings_get(r->key, body, kCap - 256))
      snprintf(out, kCap, "{\"type\":\"settings.set\",\"id\":%llu,\"ok\":true,\"frame\":%u,\"values\":%s}", id,
               job->frame, body);
    else
      snprintf(out, kCap, "{\"type\":\"error\",\"id\":%llu,\"error\":\"%s\"}", id, why);
  }
  free(body);
  return out;
}

static char *SimpleReply(const Job *job) {
  const CompanionRequest *r = &job->req;
  if (r->type == kCompanionType_SettingsList || r->type == kCompanionType_SettingsGet ||
      r->type == kCompanionType_SettingsSet)
    return SettingsReply(job);
  char *out = malloc(2048);
  if (!out)
    return NULL;
  if (r->type == kCompanionType_State) {
    char fields[1536];
    g_game.state(fields, sizeof(fields));
    snprintf(out, 2048, "{\"type\":\"state\",\"id\":%llu,\"frame\":%u,%s}", (unsigned long long)r->id, job->frame, fields);
  } else if (r->type == kCompanionType_UnlockWrites) {
    char why[256] = "writes_disabled";
    bool ok = g_game.writes_allowed && g_game.unlock_writes(why, sizeof(why));
    snprintf(out, 2048, "{\"type\":\"unlock_writes\",\"id\":%llu,\"ok\":%s%s%s%s}", (unsigned long long)r->id,
             ok ? "true" : "false", ok ? "" : ",\"error\":\"", ok ? "" : why, ok ? "" : "\"");
  } else {  // write
    bool ok = true;
    for (int i = 0; i < r->count && ok; i++)
      ok = g_game.write(r->range[i].addr, r->range[i].data, r->range[i].len);
    snprintf(out, 2048, "{\"type\":\"write\",\"id\":%llu,\"frame\":%u,\"ok\":%s}", (unsigned long long)r->id, job->frame,
             ok ? "true" : "false");
  }
  return out;
}

void CompanionPort_Between(uint32_t frame) {
  if (!g_pending)
    return;
  pthread_mutex_lock(&g_mu);
  for (int j = 0; j < kMaxJobs; j++) {
    Job *job = &g_jobs[j];
    if (!job->used || job->done)
      continue;
    job->frame = frame;
    job->reply = job->req.type == kCompanionType_Read ? ReadReply(job) : SimpleReply(job);
    if (!job->reply)
      job->reply = strdup("{\"type\":\"error\",\"error\":\"out_of_memory\"}");
    job->done = true;
    g_pending--;
  }
  pthread_mutex_unlock(&g_mu);
}

void CompanionPort_Stop(void) {
  if (g_listen < 0)
    return;
  g_stop = true;
  pthread_join(g_thread, NULL);
  close(g_listen);
  unlink(g_path);
  g_listen = -1;
}

#else  // not Linux

bool CompanionPort_Start(const CompanionGame *game, const char *path) {
  fprintf(stderr, "companion: the port needs Linux\n");
  return false;
}
bool CompanionPort_Pending(void) { return false; }
void CompanionPort_Publish(const char *topic, const char *json) {}
void CompanionPort_Between(uint32_t frame) {}
void CompanionPort_Stop(void) {}

#endif
