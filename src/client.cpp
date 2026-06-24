#include <common.h>
#include <cstdint>
#include <string>
#include <vector>

static int32_t write_all(int fd, const uint8_t *buf, size_t n) {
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

static int32_t read_full(int fd, uint8_t *buf, size_t n) {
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

static inline int32_t send_req(int fd, const uint8_t *text, size_t len) {
  if (len > K_MAX_MSG)
    return -1;

  // send request
  std::vector<uint8_t> wbuf;
  buf_append(wbuf, (const uint8_t *)&len, 4); // assume little endian
  buf_append(wbuf, text, len);
  return write_all(fd, wbuf.data(), wbuf.size());
}

static inline int32_t recv_res(int fd) {
  // 4 bytes header
  std::vector<uint8_t> rbuf;
  rbuf.resize(4);
  errno = 0;
  int32_t err = read_full(fd, &rbuf[0], 4);
  if (err) {
    msg(errno == 0 ? "EOF" : "read() error");
    return err;
  }

  uint32_t len = 0;
  memcpy(&len, rbuf.data(), 4); // assume little endian
  if (len > K_MAX_MSG) {
    msg("too long");
    return -1;
  }

  // reply body
  rbuf.resize(4 + len);
  err = read_full(fd, &rbuf[4], len);
  if (err) {
    msg("read() error");
    return err;
  }

  // do something
  printf("len:%u data:%.*s\n", len, len < 100 ? len : 100, &rbuf[4]);
  return 0;
}

int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    die("socket()");
  }

  // connenct
  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(1234);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1
  int rv = connect(fd, (const struct sockaddr *)&addr, sizeof(addr));
  if (rv) {
    die("connect()");
  }

  // multiple pipelined request
  std::vector<std::string> query_list = {
      "Ema1",
      "Ema2",
      "Ema3",
      "Ema4",
      "Ema5",
      // a large menssage requires multiple event loop iterations
      std::string(K_MAX_MSG, 'E'),
      "Ema7",
  };
  for (const std::string &s : query_list) {
    int32_t err = send_req(fd, (uint8_t *)s.data(), s.size());
    if (err) {
      goto L_DONE;
    }
  }
  for (size_t i = 0; i < query_list.size(); ++i) {
    int32_t err = recv_res(fd);
    if (err) {
      goto L_DONE;
    }
  }

L_DONE:
  close(fd);
  return 0;
}
