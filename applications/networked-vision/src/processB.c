/*Adding the header files:*/
#include "./../include/processB_utilities.h"
#include "utility.h"

int main(int argc, char const *argv[])
{
    //Configures the initial state of the application
    float centerX;
    float centerY;

    //Creates a shared memory
    int *ptr = createSharedMemory("image_memory");

    //Utility variable to avoid trigger resize event on launch
    int first_resize = TRUE;

    //Initialize UI
    init_console_ui();

    //Infinite loop
    while (TRUE) {
        //Reads the bitmap image saved in the shared memory
        bmpfile_t* bmp = readSharedMemory(ptr);

        //Detect the center of the circle
        detectCircle(bmp, &centerX, &centerY);

        //Destroy the bitmap
        destroyImage(bmp);
       
        // Get input in non-blocking mode
        int cmd = getch();

        // If user resizes screen, re-draw UI...
        if(cmd == KEY_RESIZE) {
            if(first_resize) {
                first_resize = FALSE;
            }
            else {
                reset_console_ui();
            }
        }
        else {
            //Tracks the 2D motion of the circle's center
            mvaddch(centerY/20.0, centerX/20.0, 'o');
            refresh();
        }
    }
    
    //Unlinks the shared memory
    destroySharedMemory("image_memory");

    return 0;
}
