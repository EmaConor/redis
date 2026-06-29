#pragma once

#include <cassert>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <netinet/in.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <vector>

// 1 << 10 = 1KiB / 1 << 20 = 1MiB / 1 << 30 = 1GiB
constexpr size_t K_MAX_MSG = 32 << 20; // likely larger than the kernel buffer
constexpr size_t K_MAX_ARGS = 200 * 1000;

#define container_of(ptr, type, member)                                        \
  ({                                                                           \
    const typeof(((type *)0)->member) *__mptr = (ptr);                         \
    (type *)((char *)__mptr - offsetof(type, member));                         \
  })

/*
 * They are already defined in <netinet/in.h>
 * struct in_addr {
 *   uint32_t s_addr;          // IPv4 in big-endian
 * };
 *
 * IPv4:port  (sockaddr is pointless)
 * struct sockaddr_in {
 *   uint16_t sin_family;      // AF_INET IPv4
 *   uint16_t sin_port;        // port in big-endian
 *   struct in_addr sin_addr;  // IPv4
 * };
 */

static inline void msg(const char *msg) { fprintf(stderr, "%s\n", msg); }

static inline void msg_errno(const char *msg) {
  fprintf(stderr, "[errno:%d] %s\n", errno, msg);
}

static inline void die(const char *msg) {
  fprintf(stderr, "[%d] %s\n", errno, msg);
  abort();
}

// append to the back
static inline void buf_append(std::vector<uint8_t> &buf, const uint8_t *data,
                              size_t len) {
  buf.insert(buf.end(), data, data + len);
}

// remove from the front
static inline void buf_consume(std::vector<uint8_t> &buf, size_t n) {
  buf.erase(buf.begin(), buf.begin() + n);
}
