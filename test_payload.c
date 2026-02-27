#include <stdio.h>
#include <stdlib.h>

int main() {
    const char *home = getenv("HOME");
    if (!home) {
        printf("Payload: HOME is NULL. Exiting.\n");
        return 0;
    }
    printf("Payload: HOME is %s\n", home);
    return 0;
}
