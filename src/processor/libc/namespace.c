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
    // this is the function that sets the container UTM namespace, 
    // and triggers the second process of ccrun which will be run in the isolated instances
    
    struct utsname uts;
    /* Base to run the container in the new UTS namespace created by clone()*/
    /* based off man namespaces examples section - namely the part that points to 
       clone(2)
    */
    char** argv = arg;
    char* program[2];
    // size of the actual parameters to be executed:
    // remove 2 from the original call 
    // remove 2 from the Python process interpretr call that will be made by
    // child process
    const int commandSize = 4;
    char** command = (char**)malloc(sizeof(argv) - commandSize);
    for (int i = 2; i < sizeof(argv); i++) {
        if (i - 2 < 2){
            program[i - 2] = (char*) malloc(sizeof(argv[i]));
            program[i - 2] = argv[i];
            printf("program %s \n", program[i - 2]);
        }
        else {
            command[i - 2] = (char*) malloc(sizeof(argv[i]));
            command[i - 2] = argv[i];
            printf("command %s \n", command[i - 2]);
        }
    }
    char *hostname = argv[1];
    if (sethostname(hostname, strlen(hostname)) == -1){
        err(EXIT_FAILURE, "sethostname");
    }
    if (uname(&uts) == -1){
        err(EXIT_FAILURE, "uname");
    }
    printf("uts.nodename in child: %s\n", uts.nodename);
    /*example: keep the namespace open so we can see other children joining the same namespace*/
    sleep(2);
    //concatenate the program executable into only one string
    char* programConcat = (char*) malloc(sizeof(program[0]) + sizeof(program[1]));
    memset(programConcat, '\0', sizeof(programConcat));
    printf("sizeoof %i \n", sizeof(programConcat));

    //execv(program, command);
    return 0;
}

/* stack size for cloned child - clone requests the stack location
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

    pid = clone(childFunc, stackTop, CLONE_NEWUTS | SIGCHLD, argv);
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
