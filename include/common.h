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

constexpr size_t K_MAX_MSG = 4096;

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

static inline void die(const char *msg) {
  int err = errno;
  fprintf(stderr, "[%d] %s\n", err, msg);
  abort();
}

static inline int32_t write_all(int fd, const char *buf, size_t n) {
  while (n > 0) {
    ssize_t rv = write(fd, buf, n);
    if (rv <= 0)
      return -1; // error, or unexpected EOF
    assert((size_t)rv <= n);
    n -= (size_t)rv;
    buf += rv;
  }

  return 0;
}

static inline int32_t read_full(int fd, char *buf, size_t n) {
  while (n > 0) {
    ssize_t rv = read(fd, buf, n);
    if (rv <= 0)
      return -1; // error
    assert((size_t)rv <= n);
    n -= (size_t)rv;
    buf += rv;
  }

  return 0;
}

static inline int32_t send_msg(int fd, const char *text) {
  uint32_t len = (uint32_t)strlen(text);
  if (len > K_MAX_MSG)
    return -1;

  // send request
  char wbuf[4 + K_MAX_MSG];
  memcpy(wbuf, &len, 4); // assume little endian
  memcpy(&wbuf[4], text, len);

  return write_all(fd, wbuf, 4 + len);
}

static inline int32_t recv_msg(int fd, char *buf, uint32_t *len) {
  // 4 bytes header
  char rbuf[4 + K_MAX_MSG];
  errno = 0;
  int32_t err = read_full(fd, rbuf, 4);
  if (err) {
    msg(errno == 0 ? "EOF" : "read() error");
    return err;
  }

  memcpy(len, rbuf, 4); // assume little endian
  if (*len > K_MAX_MSG) {
    msg("too long");
    return -1;
  }

  // reply body
  err = read_full(fd, &rbuf[4], *len);
  if (err) {
    msg("read() error");
    return err;
  }

  memcpy(buf, &rbuf[4], *len);
  return 0;
}
