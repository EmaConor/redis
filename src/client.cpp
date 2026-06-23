#include <common.h>

static int32_t query(int fd, const char *text) {
  if (int32_t err = send_msg(fd, text)) {
    return err;
  }

  uint32_t len = 0;
  char buf[K_MAX_MSG];
  int32_t err = recv_msg(fd, buf, &len);
  if (err) {
    return -1;
  }

  // do something
  printf("server says: %.*s\n", len, buf);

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
  addr.sin_port = ntohs(1234);
  addr.sin_addr.s_addr = ntohl(INADDR_LOOPBACK); // 127.0.0.1
  int rv = connect(fd, (const struct sockaddr *)&addr, sizeof(addr));
  if (rv) {
    die("connect()");
  }

  // multiple request
  int32_t err = query(fd, "Ema1");
  if (err) {
    goto L_DONE;
  }
  err = query(fd, "Ema2");
  if (err) {
    goto L_DONE;
  }
  err = query(fd, "Ema3");
  if (err) {
    goto L_DONE;
  }

L_DONE:
  close(fd);
  return 0;
}
