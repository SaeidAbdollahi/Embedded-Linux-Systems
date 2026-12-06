# Embedded Linux and Systems Programming

Linux user-space software architecture in C for embedded and robotic applications, focusing on multiprocess execution, memory management, interprocess communication, asynchronous I/O, process supervision and distributed communication.

## Table of Contents

- [1. Introduction and Motivation](#1-introduction-and-motivation)
- [2. Embedded Linux Architecture](#2-embedded-linux-architecture)
- [3. Multiprocess Architecture and Execution](#3-multiprocess-architecture-and-execution)
- [4. Memory Organization and Management](#4-memory-organization-and-management)
- [5. Interprocess Communication and Data Exchange](#5-interprocess-communication-and-data-exchange)
- [6. Concurrency and Synchronization](#6-concurrency-and-synchronization)
- [7. Asynchronous Programming and Event-Driven I/O](#7-asynchronous-programming-and-event-driven-io)
- [8. Data Processing and Real-Time Considerations](#8-data-processing-and-real-time-considerations)
- [9. Network Programming and Communication Protocols](#9-network-programming-and-communication-protocols)
- [10. Process Supervision and Reliability](#10-process-supervision-and-reliability)
- [11. Integrated System Implementations](#11-integrated-system-implementations)
- [12. Build and Execution](#12-build-and-execution)
- [13. Repository Structure](#13-repository-structure)
- [14. Tools and Technologies](#14-tools-and-technologies)
- [About the Author](#about-the-author)
- [License](#license)

## 1. Introduction and Motivation

Modern robotic software brings together components that acquire sensor data, estimate the state of the robot, plan its motion and execute control commands. These components often operate at different frequencies and exchange data while competing for CPU time, memory bandwidth and I/O resources. On an embedded computing board, organizing these workloads is therefore as important as implementing the individual algorithms.

This repository brings together C implementations of Linux user-space programming mechanisms that support this type of architecture. Starting with process execution and memory organization, it develops communication interfaces, concurrent data processing, asynchronous event handling and distributed communication through integrated simulation applications.

The emphasis is on application-level software architecture and the operating-system interfaces that connect computational components.

## 2. Embedded Linux Architecture

The starting point is the separation between user space and kernel space. While application logic executes in user space, the Linux kernel manages scheduling, virtual memory, device access and networking. System calls and library interfaces allow independent software components to access these services and coordinate their execution.

<p align="center">
  <img src="docs/figures/linux-architecture.svg" width="760" alt="Conceptual Linux-based robotic computing architecture">
</p>


<p align="center"><em>Conceptual Linux-based robotic computing architecture</em></p>

The diagram places the implemented user-space mechanisms within a broader robotic computing architecture. Understanding these interfaces also provides a foundation for working with middleware such as ROS 2.

## 3. Multiprocess Architecture and Execution

Once computational responsibilities have been identified, they can be assigned to independent processes. Each process has its own execution context and virtual address space, providing isolation and an independent lifecycle. Concurrent processes can make overlapping progress and, when CPU resources permit, execute in parallel.

In the control application, a master process coordinates the execution of independent modules. It creates child processes using `fork()`, loads their executable images using `execvp()` and collects termination status using `waitpid()`. Konsole provides separate interactive interfaces for the application components.

<p align="center">
  <img src="docs/figures/process-architecture.svg" width="760" alt="Simplified multiprocess control architecture">
</p>


<p align="center"><em>Simplified multiprocess control architecture</em></p>


```c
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
```

Source: [`master.c`](applications/robotic-hoist-control/src/master.c#L5-L23).

After `fork()`, the parent and child have separate virtual address spaces, initially using copy-on-write. The call to `execvp()` replaces the child program image, while `_exit()` terminates the child if execution fails. This separation of execution contexts leads naturally to the question of how independent processes organize and exchange their data.

## 4. Memory Organization and Management

Each process organizes its virtual address space into regions for executable code, initialized data, BSS, heap, stack and memory mappings. Private regions isolate application state, while shared mappings allow independent processes to access common backing pages. The precise layout depends on the platform and executable.

<p align="center">
  <img src="docs/figures/memory-layout.svg" width="680" alt="Conceptual virtual address spaces and shared memory mappings">
</p>


<p align="center"><em>Conceptual virtual address spaces and shared memory mappings</em></p>

To apply this mechanism to image processing, the implementation creates a named POSIX shared-memory object using `shm_open()`, allocates its size using `ftruncate()` and maps it into the process address space using `mmap()` with `MAP_SHARED`.

```c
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
```

Source: [`utility.h`](applications/shared-memory-vision/src/utility.h#L100-L129).

The buffer is a contiguous row-major array of integers, not a shared bitmap-library pointer. For a 1600 × 600 image with four-byte integers, it occupies 3,840,000 bytes (approximately 3.66 MiB). Each process owns its own bitmap object.

The choice of buffer representation directly affects the resource budget of an embedded perception system. An eight-bit grayscale buffer of the same dimensions occupies 960,000 bytes. At an illustrative rate of 30 frames/s, the integer representation corresponds to 115.2 MB/s of payload in one direction. Shared memory avoids a separate IPC byte-stream transfer, although conversion between the bitmap and shared array still involves copies.

Memory management also involves resource ownership: checking allocation and mapping results, closing descriptors, unmapping regions and unlinking named objects at the appropriate lifecycle boundary.

## 5. Interprocess Communication and Data Exchange

With independent execution contexts and memory regions in place, the next design decision is how to exchange information. Small commands and state updates can travel through byte streams, large image buffers can use shared mappings, and signals can notify components of asynchronous events.

<p align="center">
  <img src="docs/figures/ipc-mechanisms.svg" width="760" alt="Alternative data exchange mechanisms between processes">
</p>


<p align="center"><em>Alternative data exchange mechanisms between processes</em></p>

| Mechanism | Data model | Engineering consideration | Repository scope |
|---|---|---|---|
| Anonymous pipe | Local byte stream | Descriptor inheritance and blocking | Background concept |
| Named pipe (FIFO) | Local byte stream | Message framing and reader availability | Implemented |
| POSIX shared memory | Mapped data buffer | Ownership and synchronization | Implemented |
| Unix signals | Event notification | Limited payload and handler safety | Implemented |
| TCP socket | Ordered network byte stream | Framing, connection lifecycle and latency | Prototype |
| UDP socket | Datagram | Loss, ordering and application recovery | Background concept |

The control application uses named FIFOs for commands and simulated velocity/position data. The following helper opens a FIFO, writes a null-terminated message and closes its descriptor.

```c
void sendMessage(int fd, char * pipeName, char * message){
    /*Opening the 'pipeName' pipe to write the message*/
    fd = open(pipeName, O_WRONLY);
    /*Error Checking*/ 
    if (fd<0){
        printf("Could not open the %s pipe; errno=%d\n", pipeName, errno);
        exit(1); 
    } 
    /*Writing the message*/
    write(fd, message, strlen(message)+1); 
    /*Closing the pipe*/
    close(fd); 
}
```

Source: [`utility.h`](applications/robotic-hoist-control/src/utility.h#L60-L72).

Because a FIFO carries a byte stream, the communication interface must define message boundaries and account for short reads and reader availability. Opening a write-only FIFO can block until a reader connects. For larger payloads, the image producer instead writes pixel values into a mapped array:

```c
  for(int row=0;row<IMAGE_HEIGHT;row++){
    for(int col=0;col<IMAGE_WIDTH;col++){
      //Read the current pixel from the bitmap image
      pixel = bmp_get_pixel(bmp, col, row);
      //Writes the pixel value (just the green color (mono color mode)) on the shared memory that addressed by the ptr
      ptr[row*IMAGE_WIDTH + col] = pixel->green;
    }
  }
```

Source: [`utility.h`](applications/shared-memory-vision/src/utility.h#L138-L145).

The index `row * IMAGE_WIDTH + col` defines the buffer layout shared by producer and consumer. Both sides must agree on dimensions, element type and interpretation.

## 6. Concurrency and Synchronization

Once multiple execution units exchange data, their access to shared resources must be coordinated. Threads within a process share its address space, whereas independent processes generally communicate through explicit IPC. Both approaches support concurrency and can exploit parallel execution on multicore hardware.

In the image pipeline, the producer and consumer access the same mapped region. A frame publication protocol can coordinate these accesses so that the consumer reads a complete image rather than a partially updated buffer.

A producer-consumer design can use process-shared POSIX semaphores to coordinate free and ready slots, or a mutex to protect a critical section. Double buffering can reduce contention by separating the buffer being written from the buffer being consumed.

<p align="center">
  <img src="docs/figures/frame-synchronization.svg" width="760" alt="Proposed synchronized frame publication protocol (design extension)">
</p>


<p align="center"><em>Proposed synchronized frame publication protocol (design extension)</em></p>

The implemented pipeline uses concurrent processes and shared-memory exchange. The semaphore-based protocol shown above is a design extension that illustrates how to coordinate frame ownership; POSIX threads are another architectural option. Buffer capacity, backpressure and data freshness become important when producer and consumer rates differ.

## 7. Asynchronous Programming and Event-Driven I/O

Coordination is not limited to shared data. Robotic components also need to respond to commands, incoming data and termination requests while continuing their other work. Linux supports this through descriptor readiness monitoring, non-blocking I/O and asynchronous signals.

The estimator opens its input FIFO with `O_NONBLOCK` and uses `select()` with a one-second timeout to monitor descriptor readiness.

```c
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
```

Source: [`estimator.c`](applications/robotic-hoist-control/src/estimator.c#L122-L141).

The example illustrates readiness-based I/O. Checking the results of `select()` and `read()` allows an event loop to distinguish available data from timeouts, interrupted calls and temporary unavailability (`EAGAIN`).

The actuator processes register signal handlers for termination, reset and stop events:

```c
    signal(SIGINT, sig_killhandler);
    signal(SIGUSR1,sig_resetHandler);
    signal(SIGUSR2, sig_stopHandler);
```

Source: [`motorx.c`](applications/robotic-hoist-control/src/motorx.c#L69-L71).

Signals complement descriptor-based I/O by providing asynchronous notifications. A common design pattern uses an async-signal-safe handler to set a `volatile sig_atomic_t` flag, leaving subsequent processing to the main loop. The `sigaction()` interface offers explicit control over handler behavior.

## 8. Data Processing and Real-Time Considerations

These communication and execution mechanisms can be combined into a computational pipeline. In the image-processing application, the producer generates a synthetic moving object and publishes green-channel pixel values through shared memory. The consumer reconstructs the bitmap, estimates the object center from pixel extrema and updates the display.

<p align="center">
  <img src="docs/figures/vision.svg" width="300" alt="Implemented synthetic image producer-consumer pipeline">
</p>


<p align="center"><em>Implemented synthetic image producer-consumer pipeline</em></p>

The center estimate is the midpoint of the detected bounding box:

$$
x_c=\frac{x_{\min}+x_{\max}}{2},\qquad y_c=\frac{y_{\min}+y_{\max}}{2}.
$$

The synthetic workload isolates the relationship between data exchange and image processing, using bounding-box estimation as a compact example of a computational stage.

On embedded robotic platforms, processing time, scheduling latency, jitter, memory bandwidth and queue depth determine how effectively such pipelines can meet timing requirements. Periodic execution using sleep calls provides a basic timing mechanism, while deterministic real-time operation requires additional scheduling and timing analysis. Profiling and deadline monitoring are natural extensions; no measured latency bounds are established here.

## 9. Network Programming and Communication Protocols

When computational components move from a single host to multiple computing nodes, local IPC can be complemented by network communication. TCP provides reliable, ordered byte-stream transport, whereas UDP provides datagrams without delivery or ordering guarantees. The choice depends on the application's reliability, latency and data freshness requirements.

The networked application extends the local image pipeline with IPv4 TCP client and server modes. The intended architecture sends directional commands to a remote producer, while image data remains local to each node.

<p align="center">
  <img src="docs/figures/network-architecture.svg" width="760" alt="Intended distributed command and local processing architecture">
</p>


<p align="center"><em>Intended distributed command and local processing architecture</em></p>


```c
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
```

Source: [`utility.h`](applications/networked-vision/src/utility.h#L343-L363).

The server creates a stream socket, binds an address, listens and accepts a connection. The client uses `connect()` to establish the connection. The default configuration uses loopback and port 3500; the server helper binds to `INADDR_ANY`.

The network application illustrates the client–server structure and socket lifecycle. A complete command protocol additionally needs message framing, payload validation, partial-I/O handling and connection-state management. Remote command exchange in this prototype remains unverified and requires further integration work.

Network interfaces also introduce security considerations. Restricting exposure, validating inputs, applying least-privilege permissions and authenticating peers are important design decisions. Authentication and encryption are extensions to this prototype, which is intended for an isolated development environment.

## 10. Process Supervision and Reliability

As software becomes distributed across independent processes, supervision becomes an important architectural responsibility. The control application includes a separate watchdog that reads process identifiers and activity timestamps from log files and checks activity at 60-second intervals. Its purpose is application-level inactivity monitoring and coordinated termination.

<p align="center">
  <img src="docs/figures/hoist.svg" width="780" alt="Detailed control application communication and supervision graph">
</p>


<p align="center"><em>Detailed control application communication and supervision graph</em></p>

This architecture illustrates the role of an independent supervisor. In more demanding systems, heartbeat monitoring, validated process identities, monotonic timing and explicit failure policies help distinguish an idle component from an unresponsive one.

## 11. Integrated System Implementations

The following applications bring together the operating-system mechanisms discussed above, progressing from local process coordination to shared-memory computation and networked communication.

| Implementation | Architecture | Source |
|---|---|---|
| Multiprocess control and supervision | Separate operator interfaces, simulated X/Z actuators, estimator and watchdog | [Source](applications/robotic-hoist-control/) |
| Shared-memory image processing | Independent image producer and tracking consumer | [Source](applications/shared-memory-vision/) |
| Distributed client-server communication | TCP command exchange combined with local shared-memory processing | [Source](applications/networked-vision/) |

The first application simulates a two-axis hoist, including velocity integration and a sensor error model. The second isolates image generation and processing. The third explores how the local pipeline can be extended across a network. Together they demonstrate application decomposition, communication interfaces and the tradeoffs involved in coordinating independent computational components.

## 12. Build and Execution

The applications use GCC, Make, ncurses and Konsole. The image applications additionally require libbmp (`bmpfile.h` and `-lbmp`). On Debian-based systems, common dependencies can be installed with:

```bash
sudo apt install build-essential libncurses-dev konsole
```

Install libbmp separately from an appropriate package or upstream source. From an application directory:

```bash
make
./bin/master
```

Run the applications in an isolated development environment, with one instance per IPC namespace. The original implementations were exercised through interactive simulations; the reorganized source has not yet undergone a complete build and runtime verification.

## 13. Repository Structure

```text
applications/
  robotic-hoist-control/
  shared-memory-vision/
  networked-vision/
docs/
  figures/
README.md
LICENSE
```

Each application contains its own source files, headers and Makefile. The accompanying diagrams describe the implemented architectures and related design extensions.

## 14. Tools and Technologies

| Category | Technologies |
|---|---|
| Language and platform | C, Linux, POSIX |
| Process and memory interfaces | fork, execvp, waitpid, shm_open, mmap |
| Communication and I/O | FIFOs, file descriptors, select, Unix signals, IPv4 TCP sockets |
| Development | GCC, Make, ncurses, libbmp, Konsole |
| Architecture | Multiprocess execution, producer-consumer pipelines, event handling, process supervision, client-server communication |

## About the Author

**Saeed Abdollahi | Robotics Software Engineer**

My work focuses on robotics software for autonomous systems, including ROS 2, perception, state estimation, simulation, navigation, and control across wheeled and legged robotic platforms. I am particularly interested in developing modular and reproducible robotics software that can transition from simulation to real hardware.

[GitHub](https://github.com/SaeidAbdollahi) · [LinkedIn](https://www.linkedin.com/in/saeed-abdollahi-88467b17a)

## License

See [LICENSE](LICENSE). Third-party components remain subject to their respective licensing terms.
