/*Adding the header files:*/
#include "./../include/processA_utilities.h"
#include "utility.h"

int main(int argc, char *argv[])
{   
    //Configures the initial state of the application
    int server_status = SERVER_OFF;
    int client_status = CLIENT_DISCONNECTED;
    int application_mode = APPLICATION_NORMAL;

    //Utility variable to avoid trigger resize event on launch
    int first_resize = TRUE;

    //The Image saving settings
    int id = 1;
    char capturedId[20];

    //The connection settings
    int sockfd;
    int clientCommand;
    char buffer[256];

    //Creates a shared memory
    int *ptr = createSharedMemory("image_memory");

    //Initialize UI
    init_console_ui();

    //Draws an initial circle
    drawCircle(circle.x, circle.y, ptr, FALSE, "image_saved");

    mvprintw(LINES - 1, 1, "Normal Mode");

    // Infinite loop
    while (TRUE)
    {
        //Get input in non-blocking mode
        int cmd = getch();

        //If user resizes screen, re-draw UI ...
        if(cmd == KEY_RESIZE) {
            if(first_resize) {
                first_resize = FALSE;
            }
            else {
                reset_console_ui();
            }
        }

        // Else, if user presses print button...
        else if(cmd == KEY_MOUSE) {
            if(getmouse(&event) == OK) {
                //Saving the current image
                if(check_button_pressed(print_btn, &event)) {
                    //Sets the image name
                    char imageName [20] = "image_";
                    sprintf(capturedId, "%d", id);
                    strcat(imageName, capturedId);

                    //Draws a circle and sets the capture falg to true to save the image as a .bmp file
                    drawCircle(circle.x, circle.y, ptr, TRUE, imageName);
                    //Update the image id
                    id = id + 1;

                    //Shows the message
                    mvprintw(LINES - 1, 1, "Print button pressed");
                    refresh();
                    sleep(1);
                    for(int j = 0; j < COLS - BTN_SIZE_X - 2; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }
            }
        }

        // If input is an arrow key, move circle accordingly...
        else if(cmd == KEY_LEFT || cmd == KEY_RIGHT || cmd == KEY_UP || cmd == KEY_DOWN) {
            //Receive the keyboard's controlling command if the application is in normal or client mode
            if(application_mode == APPLICATION_NORMAL || application_mode == APPLICATION_CLIENT){
                //Moves the circle
                move_circle(cmd);
                //Draws the circle marker
                draw_circle();
                //Draws the circle and save it as a bitmap image
                drawCircle(circle.x, circle.y, ptr, FALSE, "image_saved");
            }

            //If the application runs in the client mode, encode the controlling commands
            //and send it to the server application
            if(client_status == CLIENT_CONNECTED){
                //Encodes the controlling commands
                char *message = encodeClientCommand(cmd);
                //Sends the encoded data to the server
                socketWrite(sockfd, message);
            }

            //If the application runs in server mode, it decodes the controlling commands 
            //sent by the client and moves the circle
            if(server_status == SERVER_ON){
                //Read the clients controlling comands
                socketRead(sockfd, buffer);
                //Decodes the commands
                clientCommand = decodeClientCommand(buffer); 
                //Moves the circle
                move_circle(clientCommand); 
            } 
        }

        //Changes the application mode by pressing the 'TAB' key
        else if (cmd == KEY_BACKSPACE){

            //If application runs in the 'client' mode
            if(application_mode == APPLICATION_NORMAL){
               //Shows the message 
               mvprintw(LINES - 1, 1, "Client Mode");
               refresh();
               //Configures the application's state
               application_mode = APPLICATION_CLIENT;
               server_status = SERVER_OFF;

                //If the client is disconnected, try to connect to the server
               if(client_status == CLIENT_DISCONNECTED){
                   //Connects to the server based on the given IP and Port
                   sockfd = runClientMode(HOST_NAME, PORT_NUMBER);

                   //If no server is available, show the proper message and
                   //ask the user to change the mode to the 'server mode' by
                   //pressing the 'TAB' key
                   if (sockfd <0){
                    application_mode == APPLICATION_SERVER;
                    mvprintw(LINES - 1, 1, "Client Connection Failed!");
                    refresh();
                    sleep(1);
                    deleteln();
                    mvprintw(LINES - 1, 1, "Press Backspace to switch to the Server Mode");
                    sleep(1);
                   } 
               }
            } 

             //If application runs in the 'server' mode
            else if(application_mode == APPLICATION_CLIENT){
               //Shows the message
               deleteln();
               mvprintw(LINES - 1, 1, "Server Mode");
               refresh();

               //Configures the application's state
               application_mode = APPLICATION_SERVER;
               //Configures the client's state
               client_status = CLIENT_DISCONNECTED;

                //If no server is available, try to run a server
               if(server_status == SERVER_OFF){
                //Creates a TCP socket based on the given Port
                sockfd = runServerMode(PORT_NUMBER);
                //Configures the server's state
                server_status = SERVER_ON;
               }
            } 
            //If application runs in the 'normal' mode
            else if(application_mode == APPLICATION_SERVER) {
                //Shows the message
                refresh();
                mvprintw(LINES - 1, 1, "Normal Mode");

                 //Configures the application's state
                application_mode = APPLICATION_NORMAL;
                //Configures the server's state
                server_status = SERVER_OFF;
                //Configures the client's state
                client_status = CLIENT_DISCONNECTED;
            }
        }
    }
    
    //Close the window
    endwin();
    return 0;
}
