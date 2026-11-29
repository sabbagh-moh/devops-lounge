/* Minimal newlib fallback hooks required by the NumWorks nwlink ELF converter.
   They should not be reached in normal use of this GUI. */
__attribute__((noreturn)) void _exit(int status) {
  (void)status;
  for (;;) { __asm__ volatile ("nop"); }
}
int _kill(int pid, int sig) {
  (void)pid; (void)sig;
  return -1;
}
int _getpid(void) {
  return 1;
}
