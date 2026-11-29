// SPDX-License-Identifier: GPL-2.0-or-later
#include <assert.h>
#include <setjmp.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char log_text[8192];
static size_t log_size;
static int phase;
static int fail_second;
static jmp_buf failure;

int __wrap_open(const char* path, int flags, ...)
{
  (void)path;
  (void)flags;
  return 73;
}

int __wrap_mkdir(const char* path, mode_t mode)
{
  (void)path;
  (void)mode;
  return 0;
}

int __wrap_fsync(int fd)
{
  assert(fd == 73);
  return 0;
}

ssize_t __wrap_write(int fd, const void* data, size_t size)
{
  if (fd == 73)
  {
    assert(log_size + size < sizeof(log_text));
    memcpy(log_text + log_size, data, size);
    log_size += size;
    log_text[log_size] = '\0';
  }
  else
    assert(fd == STDOUT_FILENO);
  return (ssize_t)size;
}

int TestInit(void)
{
  assert(phase++ == 0);
  return 0;
}

static void First(void)
{
  assert(phase++ == 1);
}

static void Second(void)
{
  assert(phase++ == 2);
  if (fail_second)
    longjmp(failure, 1);
}

const char test_text_start = 0;
void (*const test_array_start[])(void) = {First, Second};
_Static_assert(sizeof(void*) == 8, "test fixture requires a 64-bit host");
__asm__(".global test_array_end\n.set test_array_end, test_array_start + 16");
extern void TestStartInit(void);

int main(void)
{
  log_size = 0;
  TestStartInit();
  assert(phase == 3);
  assert(strstr(log_text, "CTOR_TRACE_V1 count=2\n"));
  const char* begin0 = strstr(log_text, "CTOR_BEGIN index=0 ");
  const char* done0 = strstr(log_text, "CTOR_DONE index=0\n");
  const char* begin1 = strstr(log_text, "CTOR_BEGIN index=1 ");
  const char* done1 = strstr(log_text, "CTOR_DONE index=1\n");
  const char* complete = strstr(log_text, "CTOR_TRACE_COMPLETE\n");
  assert(begin0 && done0 && begin1 && done1 && complete);
  assert(begin0 < done0 && done0 < begin1 && begin1 < done1 && done1 < complete);

  phase = 0;
  log_size = 0;
  fail_second = 1;
  if (setjmp(failure) == 0)
  {
    TestStartInit();
    assert(!"second constructor must interrupt startup");
  }
  assert(phase == 3);
  assert(strstr(log_text, "CTOR_DONE index=0\n"));
  assert(strstr(log_text, "CTOR_BEGIN index=1 "));
  assert(!strstr(log_text, "CTOR_DONE index=1\n"));
  assert(!strstr(log_text, "CTOR_TRACE_COMPLETE\n"));
  puts("Constructor tracing preserves order and identifies an interrupted initializer");
  return 0;
}
