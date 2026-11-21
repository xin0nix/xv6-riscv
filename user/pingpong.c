// Write a program that uses UNIX system calls to “ping-pong” a byte between two processes
// over a pair of pipes, one for each direction. Measure the program’s performance, in exchanges per second.

#include "kernel/types.h"
#include "user/user.h"

int pipe_a[2];
int pipe_b[2];
const int ITERATIONS = 10 * 1000;
typedef unsigned char BOOL;

void
assert(BOOL expression, const char *message)
{
  if (!expression) {
    write(2, message, strlen(message)); // "unsafe" by design
    exit(1);
  }
}

void
parent()
{
  // write to a, read from b
  close(pipe_a[0]);
  close(pipe_b[1]);
  const char message[] = {0xDE};
  char buffer[2];
  for (int i = 0; i < ITERATIONS; ++i) {
    write(pipe_a[1], message, 1);
    read(pipe_b[0], buffer, 1);
    assert(buffer[0] == 0xAD, "child returned unexpected byte");
  }
}

void
child()
{
  // read from a, write to b
  close(pipe_a[1]);
  close(pipe_b[0]);
  const char message[] = {0xAD};
  char buffer[2];
  for (int i = 0; i < ITERATIONS; ++i) {
    read(pipe_a[0], buffer, 1);
    assert(buffer[0] == 0xDE, "parent returned unexpected byte");
    write(pipe_b[1], message, 1);
  }
}

int
main()
{
  // No error checks by design
  pipe(pipe_a);
  pipe(pipe_b);
  int from = uptime();
  int pd = fork();
  if (pd > 0) {
    parent();
  } else {
    child();
    exit(0);
  }
  wait(&pd);
  // one tick is roughly 0.1 seconds
  int ticks = (uptime() - from);
  int perf = (ITERATIONS * 10) / ticks;
  printf("Exchanges per second ~= %d\n", perf);
}
