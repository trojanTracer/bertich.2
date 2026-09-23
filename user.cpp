/*
 *  Created By: Nicklaus Bertich
 *  Date: 9/22/2026
 */


#include <iostream>
#include <unistd.h>
#include <sys/shm.h>
#include <cstdio>
using namespace std;


int* attachSharedMemory();
void displayClock(int, int, int, int);


int main (int argc, char* argv[]) {
    int elapsedSeconds = 0;

    //Immediately return if not called with 3 arguments
    if (argc != 3) {
        cout << "User process must be called using 3 arguments" << endl;
        exit(1);
    }


    int seconds = atoi(argv[1]);
    int nanoseconds = atoi(argv[2]);


    /*
     *  Print starting parameters
     */
    cout << "User started... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    cout << "Called with Interval:\t" << seconds << " seconds\t" << nanoseconds << " nanoseconds" << endl << endl;


    /*
     *  Attach to shared memory segment
     */
    int *clock = attachSharedMemory();
    int *sec = &clock[0];
    int *nano = &clock[1];


    /*
     *  Calculate and print user termination time
     */
    int terminationSecs = *sec + seconds;
    int terminationNano = *nano + nanoseconds;
    if (terminationNano >= 1000000000) {
        terminationNano = 0;
        terminationSecs++;
    }
    cout << "User... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    displayClock(*sec, *nano, terminationSecs, terminationNano);
    cout << "--Just Starting" << endl << endl;


    /*
     *  Loop to check if termination time has elapsed on system clock
     */
    int previousTic = *sec;
    do {
        if (*sec > previousTic) {
            previousTic = *sec;
            elapsedSeconds++;
        }

        cout << "User... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
        displayClock(*sec, *nano, terminationSecs, terminationNano);
        cout << "--" << elapsedSeconds << " seconds have passed since starting" << endl << endl;
    } while (terminationSecs >= *sec);


    /*
     *  Print out the last message after the allotted time has elapsed
     */
    cout << "User... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    displayClock(*sec, *nano, terminationSecs, terminationNano);
    cout << "--Terminating" << endl << endl;


    //End of the user process
    shmdt(clock);
    return 0;
}


/*
 *  Function to display clock information
 */
void displayClock(int sec, int nano, int terms, int termn) {
    printf ("SysClockSecs: %d\t", sec);
    printf("SysClockNano: %03d,%03d,%03d\n", nano / 1000000, nano / 1000 % 1000, nano % 1000);
    printf ("TermTimeSecs: %d\t", terms);
    printf("TermTimeNano: %03d,%03d,%03d\n", termn / 1000000, nano / 1000 % 1000, nano % 1000);
}


/*
 *  A function to attach a user process to the oss created shared memory
 */
int* attachSharedMemory() {
    const int BUFF_SZ = sizeof(int) * 2;

    int shm_key = ftok("oss.cpp", 0);
    if (shm_key <= 0) {
        cout << "Child:... Error in ftok" << endl;
        exit(1);
    }

    int shm_id = shmget(shm_key, BUFF_SZ, 0700);
    if (shm_id <= 0) {
        cout << "Child:... Error in shmget" << endl;
        exit(1);
    }

    int *clock = (int *)shmat(shm_id, 0, 0);
    if (clock == nullptr) {
        cout << "Child:... Error in shmat" << endl;
        exit(1);
    }

    return clock;
}