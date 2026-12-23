#pragma once

#include <stddef.h>

#include "coroed/api/task.h"

void io_init(void);
void io_destroy(void);


void io_accept_start(int listen_fd);


int io_poll(int listen_fd, int* clients, int max);

int io_recv(struct task* caller, int fd, void* buf, size_t len);
int io_send(struct task* caller, int fd, const void* buf, size_t len);
