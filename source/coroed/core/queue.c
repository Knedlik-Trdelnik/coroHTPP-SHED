#include "queue.h"

#include <stdatomic.h>

#include "coroed/api/task.h"
#include "coroed/core/spinlock.h"
//спинлоки вы мои спинлоки....

int is_empty(task_queue* queue) {
  return queue->size == 0;
}

int push(task_queue* queue, struct task* task) {
  spinlock_lock(&queue->lock);
  if (queue->size == FIBERS_LIMIT) {
    spinlock_unlock(&queue->lock);
    return 0;
  }

  queue->cycle_queue[queue->tail] = task;
  queue->size++;
  queue->tail++;
  queue->tail = queue->tail % FIBERS_LIMIT;
  spinlock_unlock(&queue->lock);
  return 15;
}

struct task* pop(task_queue* queue) {
    spinlock_lock(&queue->lock);

    if (queue->size == 0) {
        spinlock_unlock(&queue->lock);
        return NULL;
    }

    struct task* t = queue->cycle_queue[queue->head];
    queue->cycle_queue[queue->head] = NULL;
    queue->head = (queue->head + 1) % FIBERS_LIMIT;
    queue->size--;

    spinlock_unlock(&queue->lock);
    return t;
}

struct task* peek(task_queue* queue) {
  spinlock_lock(&queue->lock);
  if (is_empty(queue)) {
    spinlock_unlock(&queue->lock);
    return NULL;
  }
  struct task* ret = queue->cycle_queue[queue->head];
  spinlock_unlock(&queue->lock);
  return ret;
}

void init_queue(task_queue* queue) {
  spinlock_init(&queue->lock);
  queue->size = 0;
  queue->head = 0;
  queue->tail = 0;
}
