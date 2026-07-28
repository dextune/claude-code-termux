#define _GNU_SOURCE
#define ENOSYS 38
#include <signal.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <ucontext.h>

/* Android seccomp traps pidfd_open with SIGSYS on affected devices. Claude
 * Code's runtime uses its normal fallback when the call returns ENOSYS. */

typedef int (*sigaction_fn)(int, const void *, void *);
extern void *dlsym(void *, const char *);
#define RTLD_NEXT ((void *)-1L)
static sigaction_fn real_sigaction;

struct kernel_sigaction {
  void (*handler)(int, siginfo_t *, void *);
  unsigned long flags;
  void (*restorer)(void);
  unsigned long mask;
};

static long raw_syscall4(long number, long a1, long a2, long a3, long a4) {
#if defined(__aarch64__)
  register long x8 __asm__("x8") = number;
  register long x0 __asm__("x0") = a1;
  register long x1 __asm__("x1") = a2;
  register long x2 __asm__("x2") = a3;
  register long x3 __asm__("x3") = a4;
  __asm__ volatile("svc 0" : "+r"(x0) : "r"(x8), "r"(x1), "r"(x2), "r"(x3) : "memory");
  return x0;
#else
  (void)number;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return -1;
#endif
}

static int kernel_sigaction(int signal_number, const struct kernel_sigaction *action,
                            struct kernel_sigaction *old_action) {
  long result = raw_syscall4(SYS_rt_sigaction, signal_number, (long)action,
                             (long)old_action, 8);
  return result < 0 ? -1 : 0;
}

static struct kernel_sigaction shim_sigsys_action;

static void handle_sigsys(int signal_number, siginfo_t *info, void *context) {
#if defined(__aarch64__)
  if (info != NULL && info->si_code == SYS_SECCOMP &&
      info->si_syscall == SYS_pidfd_open && context != NULL) {
    ucontext_t *uc = (ucontext_t *)context;
    uc->uc_mcontext.regs[0] = (uint64_t)-(long)ENOSYS;
    return;
  }
#else
  (void)context;
#endif
  raw_syscall4(SYS_kill, raw_syscall4(SYS_getpid, 0, 0, 0, 0),
               signal_number, 0, 0);
  for (;;) {}
}

static int install_sigsys_handler(void) {
  shim_sigsys_action = (struct kernel_sigaction){0};
  shim_sigsys_action.handler = handle_sigsys;
  shim_sigsys_action.flags = SA_SIGINFO | SA_RESTART;
  return kernel_sigaction(SIGSYS, &shim_sigsys_action, NULL);
}

__attribute__((constructor)) static void install_initial_sigsys_handler(void) {
  (void)install_sigsys_handler();
}

static sigaction_fn get_real_sigaction(void) {
  if (real_sigaction == NULL) {
    real_sigaction = (sigaction_fn)dlsym(RTLD_NEXT, "sigaction");
  }
  return real_sigaction;
}

int sigaction(int signal_number, const struct sigaction *action,
              struct sigaction *old_action) {
  sigaction_fn fn = get_real_sigaction();
  if (fn == NULL) return -1;
  if (signal_number != SIGSYS) {
    return fn(signal_number, action, old_action);
  }
  if (old_action != NULL) {
    (void)fn(SIGSYS, NULL, old_action);
  }
  if (action != NULL) {
    return install_sigsys_handler();
  }
  return 0;
}

