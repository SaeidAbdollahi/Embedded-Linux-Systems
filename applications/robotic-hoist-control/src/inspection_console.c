/*Adding the header files*/
#include "./../include/inspection_utilities.h"
#include "./utility.h"

/*
  Defining the Global Variables:

    1-fdLocation:
      Description: a file descriptor for the 'mLocation' pipe.
*/
    int fdLocation; 

/*
 Declaring the Signals Handler Function:

 1-void sig_killhandler(int signo):
    Description: Handler for the 'Time Out' event   
*/
void sig_killhandler(int signo);

int main(int argc, char const *argv[])
{
    // Utility variable to avoid trigger resize event on launch
    int first_resize = TRUE;
    
    // End-effector coordinates
    float ee_x, ee_y;

    /*
     Defining the Local Variables:
     
     1-char location[80]:
       Description: a string to handle the location data. 

     2-char *token:
       Description: a temporary variable.
    */
    char location[80];
    char *token;

    char * mLocation = "/tmp/mLocation"; 
    mkfifo(mLocation, 0666); 

    /*
     Defining the Local Variables:

     1-fd_set fds:
       Description: a list of file descriptors that is used in the select command.

    2-struct timeval tv: 
      Description: a time structure to define the time in the select command.  
    */
    struct timeval tv;
    fd_set fds;

    /*Creating a 'Log File' to record the process information like 'PID' and 'Last Activity Time'*/
    createLogFile("./insp.txt","w+");

/*
    Defining Signals:

    1-signal(SIGINT, sig_killhandler):
        Description: a 'SIGINT' signal from the 'watchdog process' to the 'estimator process'.
                    The signal will be fired only if all the target processes be inactive
                    more the 60 seconds.
    */
    signal(SIGINT, sig_killhandler);

    // Initialize User Interface 
    init_console_ui();

    // Infinite loop
    while(TRUE)
	{	
        /*Opening the 'mLocation' pipe to read the speed data from the 'estimator processes'*/
        fdLocation = open(mLocation,O_RDONLY, O_NONBLOCK);
        /*Error Checking*/ 
        if (fdLocation<0){
            printf("Could not open the 'fdLocation' pipe; errno=%d\n", errno);
            
        }  

        /*Configuring the select command to create a non-blocking i/o operation*/
        FD_ZERO(&fds); 
        FD_SET(fdLocation, &fds);

        tv.tv_sec = 0;
        tv.tv_usec = 0;

        select(fdLocation + 1, &fds, NULL, NULL, &tv);

        /*Reading the position data*/
        read(fdLocation, location, 80);
        close(fdLocation);

        /*Extracting the current x position*/ 
        token = strtok(location, ",");
        if(token!=NULL)
            ee_x = atof(token);

        /*Extracting the current z position*/ 
        token = strtok(NULL, ",");
        if(token!=NULL)
             ee_y = atof(token);

        // Get mouse/resize commands in non-blocking mode...
        int cmd = getch();

        // If user resizes screen, re-draw UI
        if(cmd == KEY_RESIZE) {
            if(first_resize) {
                first_resize = FALSE;
            }
            else {
                reset_console_ui();
            }
        }
        // Else if mouse has been pressed
        else if(cmd == KEY_MOUSE) {

            // Check which button has been pressed...
            if(getmouse(&event) == OK) {

                // STOP button pressed
                if(check_button_pressed(stp_button, &event)) {
                    mvprintw(LINES - 1, 1, "STP button pressed");
                    /*Logging the data*/
                    logData("insp.txt", "w+");
                    /*Send the 'SIGUSR2 signal' to the target process*/
                    kill(getPID("./est.txt"), SIGUSR2);
                    kill(getPID("./mox.txt"), SIGUSR2);
                    kill(getPID("./moz.txt"), SIGUSR2);
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }

                // RESET button pressed
                else if(check_button_pressed(rst_button, &event)) {
                    mvprintw(LINES - 1, 1, "RST button pressed");
                    /*Logging the data*/
                    logData("insp.txt", "w+");
                    /*Send the 'SIGUSR1 signal' to the target process*/
                    kill(getPID("./est.txt"), SIGUSR1);
                    kill(getPID("./mox.txt"), SIGUSR1);
                    kill(getPID("./moz.txt"), SIGUSR1);
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }
            }
        }
        
        // To be commented in final version...
        switch (cmd)
        {
            case KEY_LEFT:
                ee_x--;
                break;
            case KEY_RIGHT:
                ee_x++;
                break;
            case KEY_UP:
                ee_y--;
                break;
            case KEY_DOWN:
                ee_y++;
                break;
            default:
                break;
        }
        
        // Update UI
        update_console_ui(&ee_x, &ee_y);
	}

    // Terminate
    endwin();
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
        /*Close the resource*/
        close(fdLocation);
        /*Kill yourself!*/
        kill(getpid(), SIGKILL);
    }
}