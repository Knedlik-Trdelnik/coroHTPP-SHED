#include "io.h"

#include <assert.h>
#include <liburing.h>
#include <sys/socket.h>

#include "coroed/api/event.h"
#include "coroed/core/spinlock.h"

struct io_op {
  struct event done;
  int result;
};

static struct io_uring ring;
static struct spinlock ring_lock;
void io_init(void) {
  spinlock_init(&ring_lock);
  int code = io_uring_queue_init(256, &ring, 0);
  assert(code == 0);
}

void io_destroy(void) {
  io_uring_queue_exit(&ring);
}

static struct io_uring_sqe* sqe_lock(void) {
  spinlock_lock(&ring_lock);
  struct io_uring_sqe* sqe = io_uring_get_sqe(&ring);
  while (sqe == NULL) {
    io_uring_submit(&ring);
    sqe = io_uring_get_sqe(&ring);
  }
  return sqe;
}

void io_accept_start(int listen_fd) {
  struct io_uring_sqe* sqe = sqe_lock();
  io_uring_prep_accept(sqe, listen_fd, NULL, NULL, 0);
  //кладу в sqeоперацию на принятия подключения
  io_uring_sqe_set_data(sqe, NULL);
  //кладу в userdata null
  spinlock_unlock(&ring_lock);
}

int io_poll(int listen_fd, int* clients, int max) {
  spinlock_lock(&ring_lock);
  io_uring_submit(&ring);
  spinlock_unlock(&ring_lock);

  int count = 0;
  struct io_uring_cqe* cqe = NULL;
  while (count < max && io_uring_peek_cqe(&ring, &cqe) == 0) {
    struct io_op* op = io_uring_cqe_get_data(cqe);
    int result = cqe->res;
    io_uring_cqe_seen(&ring, cqe);

    if (op == NULL) {
      if (result >= 0) {
        clients[count++] = result;
        //если это была просто установку соединения, то пора бы уже обработать созданный сокет
      }
      io_accept_start(listen_fd);
    } else {
      op->result = result;
      event_fire(&op->done);
    }
  }
  return count;
}

int io_recv(struct task* caller, int fd, void* buf, size_t len) {
  struct io_op op;
  event_init(&op.done);
  struct io_uring_sqe* sqe = sqe_lock();
  io_uring_prep_recv(sqe, fd, buf, len, 0);
  io_uring_sqe_set_data(sqe, &op);
  spinlock_unlock(&ring_lock);
  event_wait(caller, &op.done);
  return op.result;
}
//TODO:намазать макросов
int io_send(struct task* caller, int fd, const void* buf, size_t len) {
  struct io_op op;
  event_init(&op.done);
  struct io_uring_sqe* sqe = sqe_lock();
  io_uring_prep_send(sqe, fd, buf, len, MSG_NOSIGNAL);
  io_uring_sqe_set_data(sqe, &op);
  spinlock_unlock(&ring_lock);
  event_wait(caller, &op.done);
  return op.result;
}
