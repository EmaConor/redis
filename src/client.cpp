#include <common.h>
#include <cstdint>
#include <cstring>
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

static int32_t send_req(int fd, const std::vector<std::string> &cmd) {
  uint32_t len = 4;
  for (const std::string &s : cmd) {
    len += 4 + s.size();
  }
  if (len > K_MAX_MSG)
    return -1;

  // send request
  std::vector<uint8_t> wbuf;
  buf_append(wbuf, (const uint8_t *)&len, 4); // assume little endian
  uint32_t n = cmd.size();
  buf_append(wbuf, (const uint8_t *)&n, 4);
  for (const std::string &s : cmd) {
    uint32_t size = (uint32_t)s.size();
    buf_append(wbuf, (const uint8_t *)&size, 4);
    buf_append(wbuf, (const uint8_t *)s.data(), s.size());
  }
  // char wbuf[4 + K_MAX_MSG];
  // memcpy(&wbuf[0], &len, 4);
  // uint32_t n = cmd.size();
  // memcpy(&wbuf[4], &n, 4);
  // size_t cur = 8;
  // for (const std::string &s : cmd) {
  //   uint32_t p = (uint32_t)s.size();
  //   memcpy(&wbuf[cur], &p, 4);
  //   memcpy(&wbuf[cur + 4], s.data(), s.size());
  //   cur += 4 + s.size();
  // }
  return write_all(fd, wbuf.data(), 4 + len);
}

static int32_t recv_res(int fd) {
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

  // printf the result
  uint32_t rescode = 0;
  if (len < 4) {
    msg("bad request");
    return -1;
  }

  memcpy(&rescode, &rbuf[4], 4);
  // do something
  if (len - 4 > 0) {
    printf("server says [%u] %.*s\n", rescode, len - 4, &rbuf[8]);
  } else {
    printf("server says [%u]\n", rescode);
  }
  return 0;
}

int main(int argc, char *argv[]) {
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
  std::vector<std::string> cmd;
  for (int i = 1; i < argc; ++i) {
    cmd.push_back(argv[i]);
  }
  int32_t err = send_req(fd, cmd);
  if (err) {
    goto L_DONE;
  }
  err = recv_res(fd);
  if (err) {
    goto L_DONE;
  }

L_DONE:
  close(fd);
  return 0;
}
