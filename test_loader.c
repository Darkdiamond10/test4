#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/memfd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static int create_memfd(const char *name) {
  return (int)syscall(SYS_memfd_create, name, MFD_CLOEXEC);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Usage: %s <binary_to_exec>\n", argv[0]);
        return 1;
    }

    const char *binary_path = argv[1];
    FILE *f = fopen(binary_path, "rb");
    if (!f) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(fsize);
    fread(buf, 1, fsize, f);
    fclose(f);

    int memfd = create_memfd("test_memfd");
    if (memfd < 0) { perror("memfd_create"); return 1; }

    write(memfd, buf, fsize);
    lseek(memfd, 0, SEEK_SET);

    pid_t child = fork();
    if (child == 0) {
        char *args[] = {"test_proc", NULL};
        char *env[] = {NULL};
        
        // Try fexecve with RW fd
        fexecve(memfd, args, env);
        perror("fexecve failed");
        exit(1);
    }
    
    int status;
    waitpid(child, &status, 0);
    return 0;
}
