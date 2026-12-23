#include <assert.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "coroed/api/io.h"
#include "coroed/api/log.h"
#include "coroed/api/task.h"

#include <stdatomic.h>
//curl -i localhost:8080/hello/stat
//sudo apt install liburing-dev
//TODO: Read about semaphores readers-writes problem and sema
// mojo посмтреть
/*
struct test {
  const char* name;
  void (*rountine)();
};

void test_counter();
void test_event();
void test_print();
void test_custom();
*/
static atomic_int_least64_t flag = 1;


void print_stat(){
    tasks_print_statistics();
}

TASK_DEFINE(handler, void, argument) {
  int fd = (int)(intptr_t)argument;
  char request[1024];
  int n = io_recv(__self, fd, request, sizeof(request) - 1);
  if (n > 0) {
    request[n] = '\0';

    char name[128];
    char body[256] = "";
    const char* status = "404 Not Found";
    if (sscanf(request, "GET /hello/%127[A-Za-z0-9_.-]", name) == 1) {
      status = "200 OK";
      snprintf(body, sizeof(body), "{\"message\": \"%s\"}", name);
    }
    if (strcmp(name, "stat") == 0) {
        print_stat();
    }

    char response[512];
    int len = snprintf(
        response, sizeof(response),
        "HTTP/1.1 %s\r\nContent-Type: application/json\r\n"
        "Content-Length: %zu\r\nConnection: close\r\n\r\n%s",
        status, strlen(body), body
    );
    io_send(__self, fd, response, len);
  }
  close(fd);
}

TASK_DEFINE(server, void, argument) {
  int listen_fd = (int)(intptr_t)argument;
  io_accept_start(listen_fd);
  while (flag) {
    int clients[32];
    int count = io_poll(listen_fd, clients, 32);
    for (int i = 0; i < count; ++i) {
      GO(handler, (void*)(intptr_t)clients[i]);
    }
    YIELD;
  }
}


static int listen_on(int port) {
 int fd = socket(AF_INET, SOCK_STREAM, 0);
 // AF - ipV4
 // SOCK_STREAM - Tcp
 assert(fd >= 0);
 int one = 1;
 setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
 // 3- быстрое освобождение  после закрытия сервера и слушаем порт только мы
 struct sockaddr_in addr = {.sin_family = AF_INET, .sin_port = htons(port)};
 // хтонс переводит порт в понятную для машины скрижалль
 int code = bind(fd, (struct sockaddr*)&addr, sizeof(addr));
 assert(code == 0);
 code = listen(fd, 512);
 assert(code == 0);
 return fd;
}


int main() {
  printf("Begin...\n");
  log_init();
  /*
  struct test tests[] = {
      {"counter", test_counter},
      {  "event",   test_event},
      {  "print",   test_print},
      {"custom",   test_custom},
      {     NULL,         NULL},
  };

  for (struct test* test = tests; test->name != NULL; ++test) {
    printf("Running test '%s'... ", test->name);
    test->rountine();
    printf("Passed!\n");
  }
   */
   io_init();
  int listen_fd = listen_on(8080);
  tasks_init();
   tasks_submit(server, (void*)(intptr_t)listen_fd);
   tasks_start();
   tasks_wait();
   tasks_destroy();

   io_destroy();

  return 0;
}
