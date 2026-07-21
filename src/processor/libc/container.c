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
#include <sys/mount.h>
#include <unistd.h>


int main(int argc, char *argv[]) {
    // excludes the root that will be assigned to another variable
    int length = sizeof(argv) / sizeof(argv[0]);
    printf("sizeof argv is %i \n", length);
    char** command = (char**) malloc(sizeof(argv));
    int pos = 0;
    char *containerRoot;
    // drops first argument as its the C program name
    for (int i = 1; i < sizeof(argv) - 4; i++) {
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
    int chrootSuccess = chroot(containerRoot);
    printf("chrootSuccess is %i\n", chrootSuccess);
    if (chrootSuccess != 0) {
        err(EXIT_FAILURE, "chret");
    }
    // mounts to the new procfs created with CLONE_NEWNS
    int mountSuccess = mount("proc", "/proc","proc", 0, NULL);
    printf("mount is %i\n", mountSuccess);
    if (mountSuccess != 0){
        err(EXIT_FAILURE, "mount");
    }
    // and stop sharing the mount namespace with the host. the standard
    // behavior is sharing

    // chroot does not automatically changes the working dir to 
    // the root of the chrooted jail.
    int chdirSuccess = chdir("/");
    printf("chdir is %i\n", chdirSuccess);
    if (chdirSuccess != 0) {
        err(EXIT_FAILURE, "chdir");
    }
    int ret = execv(command[0], command);
    if (ret != 0) {
        err(EXIT_FAILURE, "execv");
    }
    int unmountSuccess = umount("proc");
    printf("end of child container\n");

}