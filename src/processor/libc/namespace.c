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
#include <sys/mount.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>

static int childFunc(void *arg) {
    // this is the function that sets the container UTM namespace, 
    // and triggers the second process of ccrun which will be run in the isolated instances
    
    struct utsname uts;
    /* Base to run the container in the new UTS namespace created by clone()*/
    /* based off man namespaces examples section - namely the part that points to 
       clone(2)
    */
   sleep(60);
    char** argv = (char**) arg;
    if (sizeof(argv) < 4){
        err(EXIT_FAILURE, "argv");
    }
    /* Actual arguments starts at position 2
       argv[0] and argv[1] are respectively the C executable program absolute name
       and the namespace provided (to which will be set the hostname)
       by syscall sethostname.
       Note: both the interpreter (.py program) and the file 
       to be executed needs to be in the argv passed to exec 
       - see man2 execv
    */
    char** command = (char**) malloc(sizeof(argv) - 2);
    int pos = 0;
    for (int i = 2; i < sizeof(argv); i++) {
        command[pos] = (char*) malloc(sizeof(argv[i]));
        command[pos] = argv[i];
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
    // mounts a new file system for this container:
    // note: below is required to make the clone process to IGNORE
    // the shared subtree from clone with CLONE_NEWNS. by default,
    // a new mount namespace shares EVERYTHING between child and parent
    // the below instruction, starting for the root mount, unshares
    // with the parent process recursively with EVERYTHING from
    // within
    // see: man mount, man mount_namespaces and the documentation of this
    // project for more details
    int rootMount = mount("/", "/", NULL, MS_PRIVATE | MS_REC, NULL);
    if (rootMount == -1) {
        err(EXIT_FAILURE, "rootMount");
    }
    printf("rootMount is %i\n", rootMount);
    
    int mountSuccess = mount("test", "/proc","proc", 0, NULL);
    printf("mountSuccess is %i\n", mountSuccess);
    if (mountSuccess == -1) {
        err(EXIT_FAILURE, "mount");
    }
    int ret = execv(command[0],command);
    if (ret != 0) {
        err(EXIT_FAILURE, "execv");
    }
    int unmountSuccess = umount("test");
    return 0;
}

/*see man 7 user_namespaces. the function below is requred to be
  able to write to the gid_map on /proc/$$/gid_map
*/
void procSetgroupsWrite(pid_t childPid, char *map) {
    char setGroupsPath[PATH_MAX];
    int fd;
    snprintf(setGroupsPath, PATH_MAX, "/proc/%jd/setgroups",
    (intmax_t) childPid);
    fd = open(setGroupsPath, O_RDWR);
    if (fd == -1) {
        /* file could not be opened. This can happen if the underlying system does
           not support /proc/$$/setgroups. If the file does not exist, then no
           further action is required        
        */
       if (errno != ENOENT){
            fprintf(stderr, "ERROR: open %s: %s \n", setGroupsPath, strerror(errno));
       }
       return;
    }
    if (write(fd, map, strlen(map)) == -1) {
        // error upon writing to gid_map file of the process
        fprintf(stderr, "ERROR: write %s: %s \n", setGroupsPath, strerror(errno));
    }
    close(fd);
}

/* function to update the map for user id in file uid_map.
   only one string is expected in map_file, namely 0 <pid> 1
   which will be invoked by the parent process
*/

void update_map(char *mapping, char *map_file) {
    int fd;
    size_t map_len = strlen(mapping);
    fd = open(map_file, O_RDWR);
    if (fd == -1) {
        // error upon file opening
        fprintf(stderr, "ERROR: open %s: %s \n", map_file, strerror(errno));
        exit(EXIT_FAILURE);
    }
    //note: write is done directly to a file descriptor, different to 
    //fwrite from file.h which acts over a (possibly buffered) FILE *structure
    // more low-level, but I'm writing here to a special file. 
    if (write(fd, mapping, map_len) != map_len) {
        // error upon file writing - not all bytes were written
        fprintf(stderr, "ERROR: open %s: %s \n", map_file, strerror(errno));
        exit(EXIT_FAILURE);
    }
    close(fd);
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

    pid = clone(childFunc, stackTop, CLONE_NEWUTS 
                                     | CLONE_NEWPID
                                     | CLONE_NEWNS
                                     | CLONE_NEWUSER
                                     | SIGCHLD, argv);
    if (pid == -1) {
        err(EXIT_FAILURE, "clone");
    }
    printf("childPID is %i \n", pid);
    // Step 5: map a uid from the host to a uid in the user namespace.
    // I need to:
    // - retrieve the pid to write to /proc/<pid>/uid_map
    // - write the map to get the executing uid as root's 0 in
    // this namespace so it will inherit privileges like the ones that
    // can be used in CAP_SYS_ADMIN
    // in other words '0 1000 1' - 0 is ID inside the namespace and 1000 is the ID outside
    // the namespace - unprivileged user outisde has privilege in this namespace
    // otherwise you cannot do anything execve, chroot, etc.
    // the parent process needs to write to this file as it is the only
    // between the two that is in the parent user namespace of the process pid,
    // which is the host user namespace.

    if (munmap(stack, STACK_SIZE)){
        err(EXIT_FAILURE, "munmap");
    }
    sleep(1);

    if (uname(&uts) == -1) {
        err(EXIT_FAILURE, "uname");
    }
    if (waitpid(pid, NULL, 0) == -1){
        err(EXIT_FAILURE, "waitpid");
    }
    // in case of container abort
    int unmountSuccess = umount("proc");
    printf("Child has terminated\n");
    exit(EXIT_SUCCESS);

}