/*
    program to make syscalls to spawn the UTS namespace and then assign the containers to be
    executed to this namespace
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

static int childFunc(void *arg) {
    // this is the function that will trigger the second process of ccrun
    struct utsname uts;
    /* Base to run the container in the new UTS namespace created by clone()*/
    /* based off man namespaces examples section - namely the part that points to 
       clone(2)
    */
    if (sethostname(arg, strlen(arg)) == -1){
        err(EXIT_FAILURE, "sethostname");
    }
    if (uname(&uts) == -1){
        err(EXIT_FAILURE, "uname");
    }
    printf("uts.nodename in child: %s\n", uts.nodename);
    /*example: keep the namespace open so we can see other children joining the same namespace*/
    sleep(1000);

    //child terminates
    return 0;
}

/* stack size for cloned child - clone requests the stack locatino
   as one of the parameters, once it cannot use the same stack
   as its parent process due to the fact that they may share memory
*/
#define STACK_SIZE (1024 * 1024)

int main(int argc, char *argv[]){
    char *stack;
    char *stackTop;
    pid_t pid;
    struct utsname uts;

    if (argc < 2){
        fprintf(stderr, "usage: %s <child-hostname>\n", argv[0]);
        exit(EXIT_SUCCESS);
    }

    //malloc could be used here, but see notes in the manual
    stack = mmap(NULL, STACK_SIZE, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_STACK, -1, 0);   
    
    if (stack == MAP_FAILED) {
        err(EXIT_FAILURE, "mmap");
    }

    stackTop = stack + STACK_SIZE; // the process can use the addressed space
    // between stack and stackTop (see pointer arithmetic)

    /* spawns child process in here
       its execution starts in the function defined by childProcess
    */

    pid = clone(childFunc, stackTop, CLONE_NEWUTS | SIGCHLD, argv[1]);
    if (pid == -1) {
        err(EXIT_FAILURE, "clone");
    }
    if (munmap(stack, STACK_SIZE)){
        err(EXIT_FAILURE, "munmap");
    }

    sleep(1);

    if (uname(&uts) == -1) {
        err(EXIT_FAILURE, "uname");
    }
    printf("uts.nodename in parent: %s\n", uts.nodename);
    if (waitpid(pid, NULL, 0) == -1){
        err(EXIT_FAILURE, "waitpid");
    }
    printf("Child has terminated");
    exit(EXIT_SUCCESS);

}
