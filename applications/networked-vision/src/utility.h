/*Adding the header files:*/

/*1-Standard C Library*/
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

/*2-File Descriptor Management*/
#include <fcntl.h>

/*3-Bitmap Management*/
#include <bmpfile.h>

/*4-Shared Memory Management*/
#include <sys/mman.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <sys/types.h>

/*5-Socket and Networking Management*/
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h> 

/*Define Macros:*/

/*Bitmap Macros:*/
#define IMAGE_WIDTH  1600
#define IMAGE_HEIGHT  600
#define IMAGE_DEPTH  4

/*
  Application State Macros:

  1-APPLICATION_NORMAL: The application works in the 'normal mode' (No Networking)
  2-APPLICATION_CLIENT: The application works in the 'client mode' (Networking) that process 'A' sends the controlling commnds
    (KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN) to the server application to move the circle.
  3-APPLICATION_SERVER: The application works in the 'server mode' (Networking) that process 'A' receives the controlling command
    from client application to move the circle.

 */
#define APPLICATION_NORMAL 0
#define APPLICATION_CLIENT 1
#define APPLICATION_SERVER 2

/*
  Server-Client Address Configuration and States:

  1-PORT_NUMBER: The port number of the socekt.
  2-HOST_NAME: The Hostname (IP) of the socket.
  3-SERVER_OFF: The server is off (No active server to accept the client connection request).
  4-SERVER_ON: The server is on (The server is running (or already has been runned) to accept a client connection request).
  5-CLIENT_DISCONNECTED: The client is off (No active client to connect to the server).
  6-CLIENT_CONNECTED:  The client is on (The client is connecting (or already has been connected) to the server).
  */
#define PORT_NUMBER 3500
#define HOST_NAME "127.0.0.1"
#define SERVER_OFF  0
#define SERVER_ON   1
#define CLIENT_DISCONNECTED 0 
#define CLIENT_CONNECTED 1


/*
  Declaring functions:

  1-bmpfile_t * createImage(int width, int height, int depth)
    Description: A function to create a bitmap image with dimensions (width x height x depth).

  2-void destroyImage(bmpfile_t *bmp)
    Description: A function to remove the 'bmp' image from the memory.

  3-int getImageSize()
    Description: A function to calculate the size of the image.

  4-int* createSharedMemory(const char *sharedMemoryName)
    Description: A function to create a named shared memory. 

  5-void writeSharedMemory(int *ptr, bmpfile_t *bmp)
    Description: A function to save the current 'bmp' image into the shared memory.

  6-bmpfile_t* readSharedMemory(int *ptr)
    Description: A function to create a Bitmap image from data that is saved in the shared.

  7-void clearSharedMemory(int *ptr)
    Description: A function to clear the current shared memeory.  

  8-void destroySharedMemory(const char *sharedMemoryName)
    Description: A function to unlink the shared memory.

  9-void detectCircle(bmpfile_t *bmp, float *centerX, float *centerY)
    Description: A function to detect the coordinate of circle's center in the bmp image.

  10-void drawCircle(int centerX, int centerY, int *ptr, bool capture,  const char *filename)
    Description: A function to draw a circle (centerX, centerY) in the 'bmp' image.

  11-int runServerMode(int port_number)
    Description: A function to create a server application based on the TCP/IP connection.

  12-int runClientMode(const char *host_name, int port_number)
    Description: A function to create a client application based on the TCP/IP connection.

  13-void socketWrite(int sockfd, const char *message)
    Description: A function to write on the current opened socket connection.

  14-void socketRead(int sockfd, char *buffer)
    Description: A function to read from the current opened socket connection.

  15-int decodeClientCommand(char *buffer)
    Description: A function to decode the received message from the client application to use in the server application.

  16-char* encodeClientCommand(int command)
    Description: A function to encode the client application's message to send to the server application.

  17-void error(char *msg)
    Description: A function to print the error message in the  standard error output terminal.
*/

/*Bitmap Image Operations*/
bmpfile_t * createImage(int width, int height, int depth);
void destroyImage(bmpfile_t *bmp);
int getImageSize();

/*Shared Memory OPerations*/
int* createSharedMemory(const char *sharedMemoryName);
void writeSharedMemory(int *ptr, bmpfile_t *bmp);
bmpfile_t* readSharedMemory(int *ptr);
void clearSharedMemory(int *ptr);
void destroySharedMemory(const char *sharedMemoryName);

/*Image Processing Operations*/
void detectCircle(bmpfile_t *bmp, float *centerX, float *centerY);
void drawCircle(int centerX, int centerY, int *ptr, bool capture,  const char *filename);

/*Socket and Networking Operations*/
int runServerMode(int port_number);
int runClientMode(const char *host_name, int port_number);
void socketWrite(int sockfd, const char *message);
void socketRead(int sockfd, char *buffer);
int decodeClientCommand(char *buffer);
char* encodeClientCommand(int command);

/*Error Handeling Operations*/
void error(char *msg);


/*A function to create a bitmap image with dimensions (width x height x depth).*/
bmpfile_t * createImage(int width, int height, int depth){
  //Creates a Bitmap image based on the gicen size
  return bmp_create(width, height, depth);
}

/*A function to remove the 'bmp' image from the memory.*/
void destroyImage(bmpfile_t *bmp){
  //Destroys the bitmap image 
  bmp_destroy(bmp);
 }

/*A function to calculate the size of the image.*/
 int getImageSize(){
  //Computes the current image size
  return IMAGE_WIDTH*IMAGE_HEIGHT*sizeof(int);
}

/*A function to create a named shared memory. */
int* createSharedMemory(const char *sharedMemoryName){
  //Creates a named shared memory object with 'O_CREAT | O_RDWR' flags and '0666' permission
  int shm_fd = shm_open(sharedMemoryName, O_CREAT | O_RDWR, 0666);

  //Error Handling
  if(shm_fd == -1 ){  
    printf("Shared memory creation failed!");
    exit(1);
  }

  //Configures the size of the shared memory object
  if(ftruncate(shm_fd, getImageSize()) == -1)
    printf("Trancate failed\n");

  //Maps the memory address of the calling process to the address of the shared memory 
  int *ptr = (int *)mmap(NULL, getImageSize(), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);

   //Error Handling
  if (ptr == MAP_FAILED) {
    printf("Map failed\n");
  }

    //Returns the 'ptr' that points to the address of the shared memory
    return ptr;
}

/*A function to save the current 'bmp' image into the shared memory.*/
void writeSharedMemory(int *ptr, bmpfile_t *bmp){
  //Creates a pixel object
  rgb_pixel_t *pixel;

  //Writes on the shared memory
  for(int row=0;row<IMAGE_HEIGHT;row++){
    for(int col=0;col<IMAGE_WIDTH;col++){
      //Read the current pixel from the bitmap image
      pixel = bmp_get_pixel(bmp, col, row);
      //Writes the pixel value (just the green color (mono color mode)) on the shared memory that addressed by the ptr
      ptr[row*IMAGE_WIDTH + col] = pixel->green;
    }
  }
}

/*A function to create a Bitmap image from data that is saved in the shared.*/
bmpfile_t* readSharedMemory(int *ptr){

  //Create a pixel object
  rgb_pixel_t pixel;
  pixel.blue = 255;
  pixel.red = 255;
  pixel.alpha = 0;

  //Creats an empty bitmap image
  bmpfile_t *bmp = createImage(IMAGE_WIDTH, IMAGE_HEIGHT, IMAGE_DEPTH);

  //Reads from the shared memory
  for(int row=0; row<IMAGE_HEIGHT; row++){
    for(int col=0; col<IMAGE_WIDTH; col++){
      //Read the pixel value (just the green color (mono color mode)) from the shared memory that addressed by the ptr 
      pixel.green = ptr[row*IMAGE_WIDTH + col];
      //Set the pixel on the bitmap image
      bmp_set_pixel(bmp, col, row, pixel);
    }
  }

  //Creates an output image
  bmp_save(bmp, "out");

  //Returns the bmp
  return bmp;
}

/*A function to clear the current shared memeory.  */
void clearSharedMemory(int *ptr){
  //Clears the shared memory that addressed by the ptr 
  for(int i=0; i<IMAGE_WIDTH*IMAGE_HEIGHT; i++){
    ptr[i] = 0;
  }
}

/*A function to unlink the shared memory.*/
void destroySharedMemory(const char *sharedMemoryName){
  //Removes the shared memory object
  shm_unlink(sharedMemoryName);
}

/*A function to detect the coordinate of circle's center in the bmp image.*/
void detectCircle(bmpfile_t *bmp, float *centerX, float *centerY){

  //Sets the initial value for the detected minimum and maximum coordinates of the circle
  int row_min = IMAGE_HEIGHT;
  int row_max = 0;
  int col_min = IMAGE_WIDTH;
  int col_max= 0; 

  //Finds the minimum and maximum coordinates of the circle 
  for(int row = 0; row < IMAGE_HEIGHT; row++) {
    for(int col = 0; col < IMAGE_WIDTH; col++) {
      rgb_pixel_t *pixel = bmp_get_pixel(bmp, col, row);
        if((pixel->blue == 255) && (pixel->green == 100) && (pixel->red == 255)){

          if(col<col_min){
              col_min = col;
          }

          if(col>col_max){
              col_max = col;
          }

          if(row<row_min){
              row_min = row;
          }

          if(row>row_max){
              row_max = row;
          }
        }
     }
   }

  //Computes the coordinates of the circle's center
  *centerX = (col_min + col_max)/2.0;
  *centerY = (row_min + row_max)/2.0;
 }

/*A function to draw a circle (centerX, centerY) in the 'bmp' image.*/
void drawCircle(int centerX, int centerY, int *ptr, bool capture, const char *filename){
    //Data structure for storing the bitmap file
    bmpfile_t *bmp;
    
    //Data type for defining pixel colors (BGRA)
    rgb_pixel_t pixel = {0, 100, 0, 0}; 

  /* Instantiate bitmap, passing three parameters:
    - width of the image (in pixels)
    - Height of the image (in pixels)
    - Depth of the image (1 for greyscale images, 4 for colored images)
  */
    bmp = createImage(IMAGE_WIDTH, IMAGE_HEIGHT, IMAGE_DEPTH);
  
  //Draws a circle based on the given center and radius:
  int radius = 20;
  for(int x = -radius; x <= radius; x++) {
    for(int y = -radius; y <= radius; y++) {
      //If distance is smaller, point is within the circle
      if(sqrt(x*x + y*y) < radius) {
        //Color the pixel at the specified (x,y) position with the given pixel values
        bmp_set_pixel(bmp, centerX*20 + x, centerY*20 + y, pixel); 
      }
    }
  }
  
  //If image capture flag is enabled
  if (capture){
    //Save the bitmap image as .bmp file 
     bmp_save(bmp, filename);
  }

  //Updates the Shared Memory
  writeSharedMemory(ptr, bmp);
  
  //Free resources before termination
  bmp_destroy(bmp);
}

/*A function to create a client application based on the TCP/IP connection.*/
int runServerMode(int port_number){

  int sockfd, newsockfd, portno, clilen;
  struct sockaddr_in serv_addr, cli_addr;

  int n;
  char buffer[256];

  //Creates a socket
  sockfd = socket(AF_INET, SOCK_STREAM, 0);
  //Error Handling
  if (sockfd < 0) 
    error("ERROR opening socket");

  //Config the server address
  bzero((char *) &serv_addr, sizeof(serv_addr));
  serv_addr.sin_family = AF_INET;
  serv_addr.sin_addr.s_addr = INADDR_ANY;
  serv_addr.sin_port = htons(port_number);

  //Bind the socket to the IP address
  if (bind(sockfd, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) 
    error("ERROR on binding");
            
  //Server is ready! Waits for new client to request
  listen(sockfd,5);

  //Accepts the request
  clilen = sizeof(cli_addr);
  newsockfd = accept(sockfd, (struct sockaddr *) &cli_addr, &clilen);

  //Error Handling
  if (newsockfd < 0)
    error("ERROR on accept");

  //Returns the socket's file descriptor
  return newsockfd;
}

/*A function to create a client application based on the TCP/IP connection.*/
int runClientMode(const char *host_name, int port_number){
  
  int sockfd, portno;

  struct sockaddr_in serv_addr;
  struct hostent *server;

  int n;
  char buffer[256];

  //Creates a socket
  sockfd = socket(AF_INET, SOCK_STREAM, 0);

  //Error Handling
  if (sockfd < 0) 
    error("ERROR opening socket");

  //Configures the Hostname
  server = gethostbyname(host_name);

  //Error Handling
  if (server == NULL) {
    fprintf(stderr,"ERROR, no such host\n");
    exit(0);
  }

  //Configures the server address
  bzero((char *) &serv_addr, sizeof(serv_addr));
  serv_addr.sin_family = AF_INET;
  bcopy((char *)server->h_addr, (char *)&serv_addr.sin_addr.s_addr, server->h_length);
  serv_addr.sin_port = htons(port_number);

  //Connects to the server
  if (connect(sockfd,(struct sockaddr *)&serv_addr,sizeof(serv_addr)) < 0){
     return -1;
  } 
   
  //Returns the socket's file descriptor
  return sockfd;
 }

/*A function to write on the current opened socket connection.*/
void socketWrite(int sockfd, const char *message){
  //Writes message to the socket
  int n = write(sockfd, message,sizeof(message));

  //Error Handling
  if (n < 0) 
    error("ERROR writing to socket");
}

/*A function to read from the current opened socket connection.*/
void socketRead(int sockfd, char *buffer){
  bzero(buffer,256);

  //Reads message from the socket
  int n = read(sockfd,buffer,255);

  //Error Handling
  if (n < 0) 
    error("ERROR reading from socket");
}

/*A function to decode the received message from the client application to use in the server application.*/
int decodeClientCommand(char *buffer){
  int cmd = -1;

  //Decode the key pressed by the client application:
  if(strcmp(buffer, "LEFT"))
    cmd = KEY_LEFT;

  if(strcmp(buffer, "RIGHT"))
    cmd = KEY_RIGHT;

  if(strcmp(buffer, "UP"))
    cmd = KEY_UP;

  if(strcmp(buffer, "DOWN"))
    cmd = KEY_DOWN;      

  //Detected pressed key
  return cmd;
}

/*A function to encode the client application's message to send to the server application.*/
char* encodeClientCommand(int command){
    char *message = malloc(10);
    
    //Encode the pressed key by the client application
    switch (command)
    {
    case KEY_LEFT:
      strcpy(message, "LEFT");
      break;
    case KEY_RIGHT:
      strcpy(message, "RIGHT");
      break;
    case KEY_UP:
      strcpy(message, "UP");
      break;
    case KEY_DOWN:
      strcpy(message, "DOWN");
      break;
    default:
      strcpy(message, "NOTHING");
      break;
    }
  
  //Encoded pressed key
  return message;
}

/*A function to print the error message in the  standard error output terminal*/
void error(char *msg){
  perror(msg);
}