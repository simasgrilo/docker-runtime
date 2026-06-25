/*
    Program to 'tidy' the container after the interpreter has already
    been initialized in the corresponding namespace. This program isolates the root
    creating a jailed root folder for the command to be executed inside the container
    making this call in the same process as the previous one prevents ccrun to be executed
    from the Python environment as the pwd (root dir) has been jailed in the destination,
    so it couldn't start the program in the correct process.
*/

#define _GNU_SOURCE
#include <err.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <sched.h>
#include <signal.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <unistd.h>

/*
int prepare(char *root){
    int rootSize = strlen(containerRoot) + strlen(cmdExec) + 2;
    char *chrootDest = (char *) calloc(rootSize, sizeof(char*));
    snprintf(chrootDest, rootSize,"%s %s", containerRoot,cmdExec);
    printf("chroot exec is %s\n", chrootDest);
    int chsuccess = chroot(containerRoot);
    printf("chsuccess is %i\n", chsuccess);
    if (chsuccess != 0) {
        err(EXIT_FAILURE, "chret");
    }
}
*/

int main(int argc, char *argv[]) {
    // excludes the root that will be assigned to another variable
    char** command = (char**) malloc(sizeof(argv) - 1);
    int pos = 0;
    char *containerRoot;
    // drops first argument as its the C program name
    for (int i = 1; i < argc; i++) {
        if (i == 1){
            // retrieve the container root
            containerRoot = (char*) malloc(sizeof(argv[i]));
            containerRoot = argv[i];
            continue;
        }
        command[pos] = (char*) malloc(sizeof(argv[i]));
        command[pos] = argv[i];
        pos++;
    }
    printf("chroot is %s\n", containerRoot);
    /*for (int i = 0; i < sizeof(command); i++)
        printf("commands are: %s\n", command[i]); */
    int chrootSuccess = chroot(containerRoot);
    printf("chrootSuccess is %i\n", chrootSuccess);
    if (chrootSuccess != 0) {
        err(EXIT_FAILURE, "chret");
    }
    int ret = execv(command[0],command);
    if (ret != 0) {
        err(EXIT_FAILURE, "execv");
    }

}