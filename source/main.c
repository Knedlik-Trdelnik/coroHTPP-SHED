#include <assert.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "coroed/api/log.h"


//TODO: Read about semaphores readers-writes problem and sema
// mojo посмтреть
struct test {
  const char* name;
  void (*rountine)();
};

void test_counter();
void test_event();
void test_print();
void test_custom();

int main() {
  printf("Begin...\n");
  log_init();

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

  return 0;
}
