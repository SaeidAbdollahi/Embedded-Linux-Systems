/*Adding the utility header file*/
#include "./utility.h"


/*
 Defining the Global Variables:

 1-float speedValue:
    Description: a float value that describs the speed of the motors.
    values: -2, -1, 0, 1, 2

 2-char speedLabel[2]:
    Description: a string that describs the label of the speed data.
    values: "X", "Z"

3-float Vx, float Vz:
    Description: a float value that describs the curretn velocity of the motors.
    values: -2, -1, 0, 1, 2

4-float Xs, float Zs:
    Description:  a float value that describs the curretn position of the motors reported by sensors.

5-float Xe, float Ze:
    Description: a float value that describs the estimation of the current position of the motors.
*/
float speedValue = 0;
char speedLabel[2];
float Vx = 0.0;
float Vz = 0.0;
float Xs, Xe = 0.0;
float Zs, Ze  = 0.0;
bool stop_reset_event_control = false;

/*
Defining the File Descriptor:

1-fdLocation:
  Description: a file descriptor for the 'mLocation' pipe.

2-fdSpeed
  Description: a file descriptor for the 'mSpeed' pipe.
*/
int fdSpeed, fdLocation; 

/*Defining the named pipes address for the 'speed data' and the location data'*/
char * mSpeed = "/tmp/mSpeed";
char * mLocation = "/tmp/mLocation"; 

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
    /*
     Defining the Local Variables:
     
     1-char speed[80]:
       Description: a string to handle the speed data. 

     2-char *token:
       Description: a temporary variable.
    */
    char speed[80];
    char *token;

    /*
     Defining the Local Variables:

     1-fd_set fds:
       Description: a list of file descriptors that is used in the select command.

    2-struct timeval tv: 
      Description: a time structure to define the time in the select command.  
    */
    fd_set fds;
    struct timeval tv;
    
    /*Creating a named pipe called 'mSpeed' to transfer the 'speed data'*/
    mkfifo(mSpeed, 0666); 
    /*Creating a named pipe called 'mLocation' to transfer the 'location data'*/
    mkfifo(mLocation, 0666); 

    /*
    Defining Signals:

    1-signal(SIGINT, sig_killhandler):
        Description: a 'SIGINT' signal from the 'watchdog process' to the 'estimator process'.
                    The signal will be fired only if all the target processes be inactive
                    more the 60 seconds.
            
    2-signal(SIGUSR1,sig_resetHandler):
        Description: a 'SIGUSR1' signal from the 'inspection process' to the 'estimator process'.
                    The signal will be fired only if the 'Reset Button Pressed' event happened. 

    3-signal(SIGUSR2, sig_stopHandler):
        Description: a 'SIGUSR2' signal from the 'inspection process' to the 'estimator process'.
                    The signal will be fired only if the 'Stop Button Pressed' event happened.
    */
    signal(SIGINT, sig_killhandler);
    signal(SIGUSR1, sig_resetHandler);
    signal(SIGUSR2, sig_stopHandler);


    /*Creating a 'Log File' to record the process information like 'PID' and 'Last Activity Time'*/
    createLogFile("./est.txt","w+");

    while(1){
        /*Opening the 'mSpeed' pipe to read the speed data from the 'motor x/z processes'*/
        fdSpeed = open(mSpeed,O_RDONLY|O_NONBLOCK); 
        /*Error Checking*/ 
        if (fdSpeed<0){
            printf("Could not open the 'mSpeed' pipe; errno=%d\n", errno);
            exit(1); 
        } 

        /*Configuring the select command to create a non-blocking i/o operation*/
        FD_ZERO(&fds); 
        FD_SET(fdSpeed, &fds);

        tv.tv_sec = 1;
        tv.tv_usec = 0;

        select(fdSpeed + 1, &fds, NULL, NULL, &tv);

        /*Reading the speed's command*/
        int numBytes = read(fdSpeed, speed, 80);
        /*Closing the pipe*/
        close(fdSpeed);

        if(numBytes){//If bytes available to read, then do something...

            /*Extracting the value and label of the data*/
            token = strtok(speed, ",");
            strcpy(speedLabel, token);
            
            token = strtok(NULL, ",");
            speedValue = atoi(token);
        }
    
            /*Update the velocity of the x-axis if the data is sent by the motorx process*/
            if(strcmp(speedLabel, "X")==0)
            {
                Vx = speedValue;
            }
            /*Update the x position*/
            Xs = poseUpdate(Xs, Vx);
            /*Controlling the out of boubdary situation*/
            if(Xs>40 || Xs<0){
                kill(getPID("./est.txt"), SIGUSR2);
                kill(getPID("./mox.txt"), SIGUSR2);
                kill(getPID("./moz.txt"), SIGUSR2);
            }
            /*Estimating the real value of x-position by modeling the sensor's error function*/
            Xe = Xs + getRandomError(-1, 1, Xs);
 
                
            /*Update the velocity of the z-axis if the data is sent by the motorz process*/
            if(strcmp(speedLabel, "Z")==0)
            {
                Vz = speedValue;
            }
            /*Update the z position*/
            Zs = poseUpdate(Zs, Vz);
            /*Controlling the out of boubdary situation*/
            if(Zs>10 || Zs<0){
                kill(getPID("./est.txt"), SIGUSR2);
                kill(getPID("./mox.txt"), SIGUSR2);
                kill(getPID("./moz.txt"), SIGUSR2);
                
            }
            /*Estimating the real value of z-position by modeling the sensor's error function*/
            Ze = Zs + getRandomError(-1, 1, Zs);
   
            /*Printing the flow of data in the process's console*/
            printf("Vx:%f, Vz:%f, (X_Sensor,Z_Sensor)=(%f,%f), (X_Estimate, Z_Estimate)=(%f,%f)\n", Vx, Vz, Xs,Zs,Xe,Ze);
            
            /*Sending the 'Position Message' from the 'estimator process' to the 'inspector process'*/
            sendPositionMessage(fdLocation, mLocation, Xe, Ze);

            /*Log the data to the logfile*/
            logData("est.txt", "w+");
        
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
        close(fdSpeed);
        close(fdLocation);
        /*Kill yourself!*/
        kill(getpid(), SIGKILL);
    }
}

void sig_resetHandler(int signo){
    if(signo == SIGUSR1){
        /*Change the status to reset mode*/
        stop_reset_event_control = true;
        /*Puting the system in the reset mode by back-forwarding of the robot into its initial position (0,0)*/
        speedValue = 0.0;
        Vx = -1;
        Vz = -1;
        
        while(Xs>0.0 || Zs>=0){
            if(Xs>=0)
                Xs = poseUpdate(Xs, Vx);
            if(Zs>=0)    
                 Zs = poseUpdate(Zs, Vz);
            printf("*** Reset Mode *** Vx:%f, Vz:%f, (X_Sensor,Z_Sensor)=(%f,%f), (X_Estimate, Z_Estimate)=(%f,%f)\n", Vx, Vz, Xs,Zs,Xs,Zs);
            /*Sending the 'Position Message' from the 'estimator process' to the 'inspector process'*/
            sendPositionMessage(fdLocation, mLocation, Xs, Zs);
            /*Adding some sleep to simulate the normal movements of the robot*/
            usleep(500000);
        }
        /*Change the status to reset mode finished*/
        stop_reset_event_control = false;
        /*Reseting all the variables if the robot is on its inital position*/
        Xs = 0;
        Xe = 0;
        Zs = 0;
        Ze = 0;
        Vx = 0;
        Vz = 0;
    }
}

void sig_stopHandler(int signo){
    if(signo == SIGUSR2){
        if(!stop_reset_event_control){
            /*Stopping the robot*/
            speedValue = 0.0;
            Vx = 0;
            Vz = 0;
            printf("*** Stop Mode *** Vx:%f, Vz:%f, (X_Sensor,Z_Sensor)=(%f,%f), (X_Estimate, Z_Estimate)=(%f,%f)\n", Vx, Vz, Xs,Zs,Xs,Zs);
        }else{
            printf("\n\nThe Reset Mode is active and Stop Mode is not allowed!\n\n");
        }
    }
}
