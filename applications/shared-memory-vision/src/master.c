#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/wait.h>


int spawn(const char * program, char * arg_list[]) {

  pid_t child_pid = fork();

  if(child_pid < 0) {
    perror("Error while forking...");
    return 1;
  }

  else if(child_pid != 0) {
    return child_pid;
  }

  else {
    execvp(program, arg_list);
    perror("Exec failed");
    _exit(127);
  }
}

int main() {

  char * arg_list_A[] = { "/usr/bin/konsole", "-e", "./bin/processA", NULL };
  char * arg_list_B[] = { "/usr/bin/konsole", "-e", "./bin/processB", NULL };

  // char * arg_list_C[] = { "/usr/bin/konsole", "-e", "./bin/test1", NULL };
  // char * arg_list_D[] = { "/usr/bin/konsole", "-e", "./bin/test2", NULL };

  pid_t pid_procA = spawn("/usr/bin/konsole", arg_list_A);
  pid_t pid_procB = spawn("/usr/bin/konsole", arg_list_B);

  // pid_t pid_procC = spawn("/usr/bin/konsole", arg_list_C);
  // pid_t pid_procD = spawn("/usr/bin/konsole", arg_list_D);

  int status;
  waitpid(pid_procA, &status, 0);
  waitpid(pid_procB, &status, 0);
  // waitpid(pid_procC, &status, 0);
  // waitpid(pid_procD, &status, 0);
  
  printf ("Main program exiting with status %d\n", status);
  return 0;
}

