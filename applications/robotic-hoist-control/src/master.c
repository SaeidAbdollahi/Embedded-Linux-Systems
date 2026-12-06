/*Adding the utility header file*/
#include "utility.h"

/*Creating the parent-child process*/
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
  /*Creating a 'Log File' to record the process information like 'PID' and 'Last Activity Time'*/
  createLogFile("./mas.txt","w+");
  /*Logging the data*/
  logData("mas.txt","w+");

  /*Defining the command line's arguments for different process*/
  char * arg_list_command[] = { "/usr/bin/konsole", "-e", "./bin/command", NULL };
  char * arg_list_inspection[] = { "/usr/bin/konsole", "-e", "./bin/inspection", NULL };
  char * arg_list_motorx[] = { "/usr/bin/konsole", "-e", "./bin/motorx", NULL };
  char * arg_list_motorz[] = { "/usr/bin/konsole", "-e", "./bin/motorz", NULL };
  char * arg_list_est[] = { "/usr/bin/konsole", "-e", "./bin/estimator", NULL };
  char * arg_list_wdg[] = { "/usr/bin/konsole", "-e", "./bin/watchdog", NULL };
 
  /*Creating different processes*/
  pid_t pid_cmd = spawn("/usr/bin/konsole", arg_list_command);
  pid_t pid_insp = spawn("/usr/bin/konsole", arg_list_inspection);
  pid_t pid_mox = spawn("/usr/bin/konsole", arg_list_motorx);
  pid_t pid_moz = spawn("/usr/bin/konsole", arg_list_motorz);
  pid_t pid_est = spawn("/usr/bin/konsole", arg_list_est);
  pid_t pid_wdg = spawn("/usr/bin/konsole", arg_list_wdg);

 /*Waiting for all the child processes*/
  int status;
  waitpid(pid_cmd, &status, 0);
  waitpid(pid_insp, &status, 0);
  waitpid(pid_mox, &status, 0);
  waitpid(pid_moz, &status, 0);
  waitpid(pid_est, &status, 0);
  waitpid(pid_wdg, &status, 0);

  printf ("Main program exiting with status %d\n", status);
  return 0;
}

