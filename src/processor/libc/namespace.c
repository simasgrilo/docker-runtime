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

char *getProgram(char **arg) {
    const int numArgsProgram = 1;
    char* program[numArgsProgram];
    int pos = 0;
    for (int i = 2; i < 4; i++) {
        program[pos] = (char*) malloc(sizeof(arg[i]));
        program[pos] = arg[i];
        //printf("program %s \n", program[pos]);
        pos++;
    }
    // concatenate the program executable into only one string as required by exec
    // function family
    char* programConcat = (char*) malloc(sizeof(program) * numArgsProgram);
    memset(programConcat, '\0', sizeof(programConcat));
    strcpy(programConcat,program[0]);
    /*strcat(programConcat, " ");
    strcat(programConcat,program[1]);
    for (int i = 0; i < sizeof(program); i++){
        free(program[i]);
    }*/
    //TODO there is a bug in this program which prevents any other 
    //malloc to work - what the fuck
    return programConcat;
}

static int childFunc(void *arg) {
    // this is the function that sets the container UTM namespace, 
    // and triggers the second process of ccrun which will be run in the isolated instances
    
    struct utsname uts;
    /* Base to run the container in the new UTS namespace created by clone()*/
    /* based off man namespaces examples section - namely the part that points to 
       clone(2)
    */
    char** argv = (char**) arg;
    if (sizeof(argv) < 4){
        err(EXIT_FAILURE, "argv");
    }
    //char* programConcat = getProgram(argv);
    printf("my program %s \n", programConcat);
    /* Actual arguments starts at position 2
       both the interpreter and the file to be executed needs
       to be in the argv passed to exec - see man 2 execv
    */
    char** command = (char**) malloc(sizeof(argv) - 2);
    int pos = 0;
    for (int i = 2; i < sizeof(argv); i++) {
        command[pos] = (char*) malloc(sizeof(argv[i]));
        command[pos] = argv[i];
        printf("command %s \n \n", command[pos]);
        pos++;
    }
    char *hostname = argv[1];
    if (sethostname(hostname, strlen(hostname)) == -1){
        err(EXIT_FAILURE, "sethostname");
    }
    if (uname(&uts) == -1){
        err(EXIT_FAILURE, "uname");
    }
    printf("uts.nodename in child: %s\n", uts.nodename);
    int ret = execv(command[0],command);
    if (ret != 0) {
        err(EXIT_FAILURE, "execv");
    }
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
