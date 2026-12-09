#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <threads.h>

#include "coroed/api/event.h"
#include "coroed/api/sleep.h"
#include "coroed/api/task.h"


TASK_DEFINE(print_something, void, irgored) {
    printf("\n\u266B We`ve got freaky fantasies \u266B\n");
    printf("\u266B In Night Springs \u266B\n");
    printf("\u266B Psyho killer on the run \u266B\n");
    printf("\u266B Yeah in Night Springs \u266B\n");

}

void test_custom() {
    tasks_init();
    tasks_submit(&print_something, NULL);
    tasks_start();
    tasks_wait();
    tasks_destroy();
}
