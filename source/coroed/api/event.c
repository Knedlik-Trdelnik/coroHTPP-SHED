#include "event.h"

#include <assert.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>

#include "coroed/core/spinlock.h"
#include "coroed/sched/schedy.h"

void event_init(struct event* event) {
  atomic_store(&event->is_fired, false);
  event->waiter = NULL;
  spinlock_init(&event->lock);
}

void event_wait(struct task* caller, struct event* event) {
  spinlock_lock(&event->lock);
  if (atomic_load(&event->is_fired)) {
    spinlock_unlock(&event->lock);
    return;
  }
  assert(event->waiter == NULL);
  event->waiter = caller;
  sched_park(caller);
  spinlock_unlock(&event->lock);
  sched_switch_to_scheduler(caller);
}

void event_fire(struct event* event) {
  spinlock_lock(&event->lock);
  atomic_store(&event->is_fired, true);
  struct task* waiter = event->waiter;
  event->waiter = NULL;
  spinlock_unlock(&event->lock);

  if (waiter != NULL) {
    sched_wake(waiter);
  }
}
