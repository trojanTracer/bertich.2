/*
 *  Created By: Nicklaus Bertich
 *  Date: 9/22/2026
 */


#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/shm.h>
using namespace std;


void help();
int* createSharedMemory();
int shm_id;


int main (int argc, char* argv[]) {
    int option, proc = 0, simul = 0, lifeTime = 0, iter = 0;


    /*
     *  Parse the command line arguments (-h -n -s -t -i)
     */
    //Check if no arguments are provided
    if (argc == 1) {
        cout << "Use option -h for assistance" << endl;
        cout << "Running oss with default arguments..." << endl << endl;
    }

    while ((option = getopt(argc, argv, "hn:s:t:i:")) != -1) {
        switch (option) {
            case 'h':
                help();
                return 0;
                break;
            case 'n':
                proc = atoi(optarg);
                break;
            case 's':
                simul = atoi(optarg);
                break;
            case 't':
                lifeTime = atof(optarg);
                break;
            case 'i':
                iter = atof(optarg);
                break;
            default:
                cout << "Use option -h for assistance" << endl;
                return 1;
                break;
        }
    }


    /*
     *  Input Validation
     */
    if (proc < 1 || proc > 20) {        //No more than 20 processes can be launched. No less than 1 can be launched.
        proc = 5;
    } if (simul < 1 || simul > 20) {    //Can't launch 20+ process concurrently. No less than 1 concurrently.
        simul = 2;
    } if (lifeTime < 1 || lifeTime > 20) {//Each child must run for at least 1 second. Max of 20 seconds
        lifeTime = 5;
    } if (iter < 1) {                  //Interval has to be > 0
        iter = 3;
    }


    /*
     *  Print starting parameters
     */
    cout << "OSS starting... \tPID: " << getpid() << "\tPPID: " << getppid() << endl;
    cout << "Called with:" << endl;
    cout << "-n " << proc << endl;
    cout << "-s " << simul << endl;
    cout << "-t " << lifeTime << endl;
    cout << "-i " << iter << endl << endl;


    /*
     * Get a chunk of shared memory and initialize the clock
     */
    int *clock = createSharedMemory();
    int *sec = &clock[0];
    int *nano = &clock[1];
    *sec = *nano = 0;


    /*
     *  Initially launch the limit number of processes
     */
    int count = 0;  //Current number of processes running
    int total = 0;  //Total number of processes that have launched
    pid_t userpid;  //Hold the user process id after the fork call

    while (count < simul) {
        //Fork the oss process into a new user process
        userpid = fork();
        if (userpid == 0) {
            const string arg0 = "./user";
            const string arg1 = to_string(lifeTime);
            const string arg2 = to_string(5000000);
            execlp(arg0.c_str(), arg0.c_str(), arg1.c_str(), arg2.c_str(), (char *)0);

            cout << stderr << "\tExec failed, terminating..." << endl;
            return 1;
        }

        cout << "oss has launched a new user process" << endl;
        count++;
        total++;
    }


    /*
     *  Continue to launch processes as the old ones expire
     */
    while (total < proc) {
        wait(0);
        //Fork the oss process into a new user process
        userpid = fork();
        if (userpid == 0) {
            const string arg0 = "./user";
            const string arg1 = to_string(iter);
            execlp(arg0.c_str(), arg0.c_str(), arg1.c_str(),(char *)0);

            cout << stderr << "\tExec failed, terminating..." << endl;
            return 1;
        }

        cout << "oss has launched a new user process" << endl;
        total++;
    }


    /*
     *  Wait until all user processes are finished running and output the summary
     */
    for (int i = 0; i < simul; i++)
        wait(0);
    printf("\nThe operating system dispatched a total of %d processes\n", total);


    /*
     *  End of program
     */
    shmdt(clock);
    clock = nullptr;
    shmctl(shm_id, IPC_RMID, nullptr);
    return 0;
}


/*
 *  Prints a helpful reminder of how to run this program
 */
void help() {
    cout << "The acceptable options and arguments are: " << endl;
    cout << "-h   \t    -> Displays this help message" << endl;
    cout << "-n ##\t    -> Specify the total number of processes to launch" << endl;
    cout << "-s ##\t    -> Specify the number of processes that can be running simultaneously" << endl;
    cout << "-t ##.##    -> Specify how long (in seconds) each user process run for" << endl;
    cout << "-i ##.##    -> Specify the minimum interval between child launches" << endl;
    cout << "EXAMPLE USE CASE: \t ./oss -n 5 -s 2 -t 2.5 -i 0.4" << endl;
}


/*
 *  Function to create a shared section of memory to be used by oss and user processes
 */
int* createSharedMemory() {
    const int BUFF_SZ = sizeof(int) * 2;

    int shm_key = ftok("oss.cpp", 0);
    if (shm_key <= 0) {
        cout << "Parent:... Error in ftok" << endl;
        exit(1);
    }

    shm_id = shmget(shm_key, BUFF_SZ, 0700|IPC_CREAT);
    if (shm_id <= 0) {
        cout << "Parent:... Error in shmget" << endl;
        exit(1);
    }

    int *clock = (int *)shmat(shm_id, 0, 0);
    if (clock == nullptr) {
        cout << "Parent:... Error in shmat" << endl;
        exit(1);
    }

    return clock;
}