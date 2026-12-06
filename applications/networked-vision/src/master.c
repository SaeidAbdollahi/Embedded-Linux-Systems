/*Adding the header files:*/
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>

/*Creates a new child process*/
int spawn(const char * program, char * arg_list[]) {

  pid_t child_pid = fork();

   //Error Handling
  if(child_pid < 0) {
    perror("Error while forking...");
    return 1;
  }

  //If the current process is not the parent process, then return the PID of child process
  else if(child_pid != 0) {
    return child_pid;
  }

  //Executes the 'program' that is configured by 'arg_list'
  else {
    execvp(program, arg_list);
       perror("Exec failed");
    _exit(127);
  }
}

//The main loop of the program
int main() {

  //Defines the 'konsole' configurations
  char * arg_list_A[] = { "/usr/bin/konsole", "-e", "./bin/processA", NULL };
  char * arg_list_B[] = { "/usr/bin/konsole", "-e", "./bin/processB", NULL };

  //Runs a new process by the given configuration 'arg_list_X'
  pid_t pid_procA = spawn("/usr/bin/konsole", arg_list_A);
  pid_t pid_procB = spawn("/usr/bin/konsole", arg_list_B);

  int status;
  //The parent process waits until all its child process terminate
  waitpid(pid_procA, &status, 0);
  waitpid(pid_procB, &status, 0);

  printf ("Main program exiting with status %d\n", status);
  return 0;
}

