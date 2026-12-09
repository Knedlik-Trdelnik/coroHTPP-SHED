#pragma once

#include "coroed/core/spinlock.h"
//Должен совпадать с SCHED_THREADS_LIMIT
#define FIBERS_LIMIT 512
#define PRIORITY_CNT 3

typedef struct {
  struct task* cycle_queue[FIBERS_LIMIT];
  struct spinlock lock;
  int tail;
  int head;
  int size;

} task_queue;

int is_empty(task_queue* queue);

struct task* peek(task_queue* queue);

struct task* pop(task_queue* queue);

int push(task_queue* queue, struct task* task);

void init_queue(task_queue* queue);
