/*Adding the utility header file*/
#include "./utility.h"
  
/*
 Declaring the Signals Handler Function:

 1-void sig_killhandler(int signo):
    Description: Handler for the 'Time Out' event   
*/
void sig_killhandler(int signo);

int main(int argc, char const *argv[])
{
  /*
    Defining the Global Variables:

    1-FILE *fp:
      Description: a stream to work with files.

    2-char buffer[100]:
      Description: a temporary variable.

    3-int processPID:  
      Description: a variable to save ID of the target process.

    4-int lastActivityHour, int lastActivityMin, int lastActivitySec:
      Description: a varible to work with time an record the last active time of a process.

    5-bool processActivityStatus:  
      Description: a varible to save the status of a process were it was active in the last 
      60 seconds or not.

    6-int inactiveProcessCounter: 
      Description: a varible to count the process that is inactive in the last 60 seconds. 

    7-char processLogAddress[5][20]:
      Description: a list of the processes logfiles to get the essential information like PID.

    8-int processPIDList:   
      Description: a list of the processes PIDs.
    */
  FILE *fp;
  char *token;
  char buffer[100];
  int processPID;
  int lastActivityHour;
  int lastActivityMin;
  int lastActivitySec;
  bool processActivityStatus;
  int inactiveProcessCounter = 0;
  char processLogAddress[5][20] = {"./mox.txt", "./moz.txt", "./est.txt", "./cmd.txt", "./insp.txt"};
  char processPIDList[5][20] = {"", "", "", "", ""};
  
  while(1){
    sleep(60); //wait for 60 seconds then check the activity staatus of the process
    while (inactiveProcessCounter<5){
      /*Opening the logfile of the target process to read its PID */
      fp = fopen(processLogAddress[inactiveProcessCounter], "r");
      /*Error Checking*/ 
      if (fp == NULL){
          printf("Could not open the 'mxCommand' pipe; errno=%d\n", errno);
          exit(1); 
      } 

      /*Putint the cursor at the beginig of the file.*/
      fseek(fp, 0, SEEK_SET);
      /*Reading the first 50 bytes of the file*/
      fread(buffer, 50, 1, fp);
       /*Closing the file*/
      fclose(fp);

      /*Extracting PID of the target process*/
      token = strtok(buffer, ",");
      strcpy(processPIDList[inactiveProcessCounter], token);
      processPID = atoi(token);

      /*Extracting the last active time of the target process*/
      token = strtok(NULL,",");
      lastActivityHour = atoi(token);

      token = strtok(NULL,",");
      lastActivityMin = atoi(token);

      token = strtok(NULL,",");
      lastActivitySec = atoi(token);
      
      if(inactiveProcessCounter!=2){ /*For process 2, 'estimator process', skip the activity check*/
          /*Print the last active time of the target process*/
          printf("The process %d last activity time is(H,M,S):%d:%d:%d \n",processPID, lastActivityHour, lastActivityMin, lastActivitySec);

          /*Check the activity status of the target pricess in the last 60 seconds*/
          printf("Check Activity Status in last 60 seconds...\n");
          processActivityStatus = checkTime(lastActivityHour, lastActivityMin, lastActivitySec, 60);

          if(processActivityStatus){/*If the process was inactive in the last 60 seconds*/
            /*Print information of the inactive process */
            printf("The process %d was inactive for more than 60 seconds... :(\n\n", processPID);
            /*Add 1 to the inactive process counter*/
            inactiveProcessCounter = inactiveProcessCounter + 1;
            if(inactiveProcessCounter ==5){  /*If all the processes were inactive in the last 60 seconds*/
              printf("Killing all the process :|\n");
              for(int i=0;i<5;i++){
                /*Send the 'kill signal' to all the target process*/
                printf("Killing process %s\n", processPIDList[i]);
                kill(atoi(processPIDList[i]), SIGINT);
              }
              /*Now kill yourself!*/
              kill(getpid(), SIGINT);
            }
          }else{
            /*if atleast one process was active in the last 60 seconds, ignore the cheking process */
            printf("Good! The process %d is active :)\n\n", processPID);
            inactiveProcessCounter = 0;
            break;
          }
      }else{
        /*For other process except process 2, continue the activity check*/
        inactiveProcessCounter = inactiveProcessCounter + 1;
      }
    }
  }
    return 0; 
}

/*
Defining the signal handlers function:

  1-void sig_killhandler(int signo):
    Handling the 'SIGINT' signal. The signal will be fired only if the process inactivity timer
    times out. 
*/
void sig_killhandler(int signo){
    if (signo == SIGINT){
        printf("I Received SIGINT Signal!\n");
        kill(getpid(), SIGKILL);
    }
}
