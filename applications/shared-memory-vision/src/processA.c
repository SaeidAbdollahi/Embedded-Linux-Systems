/*Adding the header files:*/
#include "./../include/processA_utilities.h"
#include "utility.h"

int main(int argc, char *argv[])
{   

    //The Image saving settings
    int id = 1;
    char capturedId [20];

    // Utility variable to avoid trigger resize event on launch
    int first_resize = TRUE;
    
    //Creates a shared memory
    int *ptr = createSharedMemory("image_memory");

    //Initialize UI
    init_console_ui();

     //Draws an initial circle
    drawCircle(circle.x, circle.y, ptr, FALSE, "image_saved");
  
    //Infinite loop
    while (TRUE)
    {
        //Get input in non-blocking mode
        int cmd = getch();

        //If user resizes screen, re-draw UI...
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
                if(check_button_pressed(print_btn, &event)) {
                    //Saving the current image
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
                    //Clears the message
                    for(int j = 0; j < COLS - BTN_SIZE_X - 2; j++) {
                        mvaddch(LINES - 1, j, ' ');
                    }
                }
            }
        }

        // If input is an arrow key, move circle accordingly...
        else if(cmd == KEY_LEFT || cmd == KEY_RIGHT || cmd == KEY_UP || cmd == KEY_DOWN) {
            //Moves the circle
            move_circle(cmd);
            //Draws the circle marker
            draw_circle();
            //Draws the circle and save it as a bitmap image
            drawCircle(circle.x, circle.y, ptr, FALSE, "image_saved");
        }
    }
    
    //Close the window
    endwin();
    return 0;
}
