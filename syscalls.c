/**
 * @file syscalls.c
 * @brief Minimal dummy system calls for bare-metal environment
 */
#include <sys/stat.h>
#include <sys/types.h>

// Dummy implementation of system functions
int _close(int file) {
    return -1;
}

int _fstat(int file, struct stat *st) {
    st->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int file) {
    return 1;
}

int _lseek(int file, int ptr, int dir) {
    return 0;
}

int _read(int file, char *ptr, int len) {
    return 0;
}

int _write(int file, char *ptr, int len) {
    // In the future, you can redirect this to UART for printf debugging
    return len;
}

void _exit(int status) {
    while(1); // Halt the CPU if exit is called
}

caddr_t _sbrk(int incr) {
    extern char _end; // Defined by linker
    static char *heap_end;
    char *prev_heap_end;

    if (heap_end == 0) {
        heap_end = &_end;
    }
    prev_heap_end = heap_end;
    heap_end += incr;

    return (caddr_t) prev_heap_end;
}
