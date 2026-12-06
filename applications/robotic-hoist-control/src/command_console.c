/*Adding the header files*/
#include "./../include/command_utilities.h"
#include "./utility.h"


/*
 Defining the Global Variables:

 1-fdx:
    Description: a file descriptor for the 'mxCommand' pipe.

  2-fdz:
    Description: a file descriptor for the 'mzCommand' pipe.
*/
int fdx, fdz; 

/*
 Declaring the Signals Handler Function:

 1-void sig_killhandler(int signo):
    Description: Handler for the 'Time Out' event   
*/
void sig_killhandler(int signo);

int main(int argc, char const *argv[])
{
    /*Creating a named pipe called 'mxCommand' to transfer the 'command data' for motorx*/
    char * mxCommand = "/tmp/mxCommand"; 
    mkfifo(mxCommand, 0666); 

    /*Creating a named pipe called 'mxCommand' to transfer the 'command data' for motorz*/
    char * mzCommand = "/tmp/mzCommand"; 
    mkfifo(mzCommand, 0666); 

    /*Creating a 'Log File' to record the process information like 'PID' and 'Last Activity Time'*/
    createLogFile("./cmd.txt","w+");

    /*
      Defining Signals:
    
      1-signal(SIGINT, sig_killhandler):
        Description: a 'SIGINT' signal from the 'watchdog process' to the 'motorx process'.
                     The signal will be fired only if all the target processes be inactive
                     more the 60 seconds.
    */
    signal(SIGINT, sig_killhandler);

    // Utility variable to avoid trigger resize event on launch
    int first_resize = TRUE;

    // Initialize User Interface 
    init_console_ui();

    // Infinite loop
    while(TRUE)
	{	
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

                // Vx++ button pressed
                if(check_button_pressed(vx_decr_btn, &event)) {
                    /*Seding the speed command for motor x*/
                    sendMessage(fdx, mxCommand, "VX-");
                    /*Logging the data*/
                    logData("cmd.txt", "w+");

                    mvprintw(LINES - 1, 1, "Horizontal Speed Decreased");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }

                // Vx-- button pressed
                else if(check_button_pressed(vx_incr_btn, &event)) {
                    /*Seding the speed command for motor x*/
                    sendMessage(fdx, mxCommand, "VX+");
                    /*Logging the data*/
                    logData("cmd.txt", "w+");

                    mvprintw(LINES - 1, 1, "Horizontal Speed Increased");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }

                // Vx stop button pressed
                else if(check_button_pressed(vx_stp_button, &event)) {
                    /*Seding the speed command for motor x*/
                    sendMessage(fdx, mxCommand, "VXS");
                    /*Logging the data*/
                    logData("cmd.txt", "w+");

                    mvprintw(LINES - 1, 1, "Horizontal Motor Stopped");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }

                // Vz++ button pressed
                else if(check_button_pressed(vz_decr_btn, &event)) {
                    /*Seding the speed command for motor z*/
                    sendMessage(fdz, mzCommand, "VZ-");
                    /*Logging the data*/
                    logData("cmd.txt", "w+");

                    mvprintw(LINES - 1, 1, "Vertical Speed Decreased");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }

                // Vz-- button pressed
                else if(check_button_pressed(vz_incr_btn, &event)) {
                    /*Seding the speed command for motor z*/
                    sendMessage(fdz, mzCommand, "VZ+");
                    /*Logging the data*/
                    logData("cmd.txt", "w+");

                    mvprintw(LINES - 1, 1, "Vertical Speed Increased");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }

                // Vz stop button pressed
                else if(check_button_pressed(vz_stp_button, &event)) {
                    /*Seding the speed command for motor z*/
                    sendMessage(fdz, mzCommand, "VZS");
                    /*Logging the data*/
                    logData("cmd.txt", "w+");
                    
                    mvprintw(LINES - 1, 1, "Vertical Motor Stopped");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }
            }
        }

        refresh();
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
        close(fdx);
        close(fdz);
        /*Kill yourself!*/
        kill(getpid(), SIGKILL);
    }
}

