#include <common.h>

static int32_t one_request(int connfd) {
  uint32_t len = 0;
  char buf[K_MAX_MSG];
  int32_t err = recv_msg(connfd, buf, &len);
  if (err) {
    return -1;
  }

  // do something
  printf("client says: %.*s\n", len, buf);

  // reply using the same protocol
  const char reply[] = "world";
  char wbuf[4 + sizeof(reply)];
  len = (uint32_t)strlen(reply);

  memcpy(wbuf, &len, 4);
  memcpy(&wbuf[4], reply, len);

  return write_all(connfd, wbuf, 4 + len);
}

int main() {
  int fd = socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    die("socket()");
  }

  // this is needed for most server applications
  int val = 1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &val, sizeof(val));

  // bind
  struct sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(1234);     // port (1234 = 0x04D2)
  addr.sin_addr.s_addr = htonl(0); // wildcard (INADDR_ANY) IP 0.0.0.0
  int rv = bind(fd, (const struct sockaddr *)&addr, sizeof(addr));
  if (rv) {
    die("bind()");
  }

  rv = listen(fd, SOMAXCONN);
  if (rv) {
    die("listen()");
  }

  while (true) {
    // accept
    struct sockaddr_in client_addr = {};
    socklen_t addrlen = sizeof(client_addr);
    int connfd = accept(fd, (struct sockaddr *)&client_addr, &addrlen);
    if (connfd < 0) {
      continue; // error
    }

    while (true) {
      int32_t err = one_request(connfd);
      if (err) {
        break;
      }
    }

    close(connfd);
  }
  return 0;
};
