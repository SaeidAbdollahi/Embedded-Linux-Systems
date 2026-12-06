/*Adding the utility header file*/
#include "./utility.h"
  
/*
 Defining the Global Variables:

 1-char command[10]:
    Description: a string massage from the 'commnad' process to the 'motorx' process.
    values: Vx-, Vx+, Vz-, Vz+, VXS

 2-float velocity:
    Description: a integer that shows the current motor speed.
    values: -2, -1, 0, 1, 2

 3-int fdCommand:
     Description: a file descriptor for the 'mxCommand' pipe.

 4-int fdSpeed:
    Description: a file descriptor for the 'mSpeed' pipe.     
*/  
char command[10];
float velocity = 0.0;
int fdCommand, fdSpeed; 

/*
 Declaring the Signals Handler Function:

 1-void sig_killhandler(int signo):
    Description: Handler for the 'Time Out' event   

 2-void sig_resetHandler(int signo):
    Description: Handler for the 'Reset Button Pressed' event.

 3-void sig_stopHandler(int signo):
    Description: Handler for the 'Stop Button Pressed' event.
*/
void sig_killhandler(int signo);
void sig_resetHandler(int signo);
void sig_stopHandler(int signo);

int main(int argc, char const *argv[])
{
    /*Creating a named pipe called 'mzCommand' to transfer the 'command data'*/
    char * mzCommand = "/tmp/mzCommand"; 
    mkfifo(mzCommand, 0666); 

    /*Creating a named pipe called 'mSpeed' to transfer the 'velocity data'*/
    char * mSpeed = "/tmp/mSpeed"; 
    mkfifo(mSpeed, 0666); 

    /*
      Defining Signals:
    
      1-signal(SIGINT, sig_killhandler):
        Description: a 'SIGINT' signal from the 'watchdog process' to the 'motorx process'.
                     The signal will be fired only if all the target processes be inactive
                     more the 60 seconds.

      2-signal(SIGUSR1,sig_resetHandler):
        Description: a 'SIGUSR1' signal from the 'inspection process' to the 'motorx process'.
                     The signal will be fired only if the 'Reset Button Pressed' event happened. 

      3-signal(SIGUSR2, sig_stopHandler):
        Description: a 'SIGUSR2' signal from the 'inspection process' to the 'motorx process'.
                     The signal will be fired only if the 'Stop Button Pressed' event happened.
    */
    signal(SIGINT, sig_killhandler);
    signal(SIGUSR1, sig_resetHandler);
    signal(SIGUSR2, sig_stopHandler);

    /*Creating a 'Log File' to record the process information like 'PID' and 'Last Activity Time'*/
    createLogFile("./moz.txt","w+");

    while(1){
        /*Opening the 'mzCommand' pipe to read the speed's command from the 'command process'*/
        fdCommand = open(mzCommand,O_RDONLY); 
        /*Error Checking*/ 
        if (fdCommand<0){
            printf("Could not open the 'mzCommand' pipe; errno=%d\n", errno);
            exit(1); 
        } 
        /*Reading the speed's command*/
        read(fdCommand, command, 10); 
        /*Closing the pipe*/
        close(fdCommand);

        /*Command for decreasing the speed*/
        if(strcmp(command,"VZ-") == 0)
        {
            /*Updating the velocity*/
            velocity = velocity - 1.0;
            /*Checking the maximum allowed velocity*/
            if(velocity < -2.0)
            {
                velocity = -2.0;
                printf("MAX Speed!\n");
            } 
        }

        /*Command for increasing the speed*/ 
        if(strcmp(command,"VZ+") == 0)
        {
            /*Updating the velocity*/
            velocity = velocity + 1;
            /*Checking the maximum allowed velocity*/
            if(velocity > 2.0)
            {
                velocity = 2.0;
                printf("MAX Speed!\n");
            }     
        }
            
        /*Command for stopping the motorz*/ 
        if(strcmp(command,"VZS") == 0)
        {
            velocity = 0.0; 
            printf("Stopped!\n");
        }
              
        /*Sending the 'Velocity Message' from 'motorz process' to the 'estimator process'. */        
        sendVelocityMessage(fdSpeed, mSpeed, velocity, "Z,"); 
        /*Log the data to the logfile*/
        logData("moz.txt", "w+"); 
    }
    return 0; 
}

/*
Defining the signal handlers function:

    1-void sig_killhandler(int signo):
      Handling the 'SIGINT' signal. The signal will be fired only if the process inactivity timer
     times out. 

    2-void sig_resetHandler(int signo):
      Handling the 'SIGUSR1' signal. The signal will be fired only if the 'Reset Button Pressed'. 
      event happened. 

    3-void sig_stopHandler(int signo):
      Handling the 'SIGUSR2' signal. The signal will be fired only if the 'Stop Button Pressed'. 
      event happened. 
*/
void sig_killhandler(int signo){
    if (signo == SIGINT){
        printf("I Received SIGINT Signal!\n");
        /*Close the resource*/
        close(fdCommand);
        close(fdSpeed);
        /*Kill yourself!*/
        kill(getpid(), SIGKILL);
    }
}

void sig_resetHandler(int signo){
    if(signo == SIGUSR1){
        velocity = 0.0;
        strcpy(command, "VZS");
        printf("*** Reset Mode ***\n");

    }
}

void sig_stopHandler(int signo){
    if(signo == SIGUSR2){
        velocity = 0.0;
        strcpy(command, "VZS");
        printf("*** Stop Mode ***\n");
    } 
}
