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
void incrementClock(int&, int&);
bool checkIfUserHasTerminated(int&);
void launchUser(double);


int main(int argc, char* argv[]) {
    int option, proc = 0, simul = 0;
    double lifeTime = 0.0, iter = 0.0;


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

            break;
        case 'n':
            proc = stoi(optarg);
            break;
        case 's':
            simul = stoi(optarg);
            break;
        case 't':
            lifeTime = stof(optarg);
            break;
        case 'i':
            iter = stod(optarg);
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
    if (proc < 1 || proc > 20) {
        //No more than 20 processes can be launched. No less than 1 can be launched.
        proc = 1;
    }
    if (simul < 1 || simul > 20) {
        //Can't launch 20+ process concurrently. No less than 1 concurrently.
        simul = 1;
    }
    if (lifeTime < 1 || lifeTime > 20) {
        //Each child must run for at least 1 second. Max of 20 seconds
        lifeTime = 3;
    }
    if (iter > 1 || iter <= 0) {
        //Interval has to be positive and smaller than 1 second
        iter = 0.2;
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
    int* clock = createSharedMemory();
    int* sec = &clock[0];
    int* nano = &clock[1];
    *sec = *nano = 0;


    /*
     *  Initially launch the limit number of processes
     */
    int count = 0;      //Current number of processes running
    int total = 0;      //Total number of processes that have launched
    int nextLaunch = iter * 1e9; //The number of nanoseconds Sys clock should be before a new process is launched

    while (count < simul) {
        incrementClock(*sec, *nano);

        //Check to determine if the necessary interval time has passed
        if (*nano > nextLaunch) {
            launchUser(lifeTime);
            count++;
            total++;

            //Update the nextLaunch value
            nextLaunch = iter * 1e9 + *nano;
        }
    }


    /*
     *  Continue to loop until until theres no more users to launch and all children have expired
     */
    while (total < proc || count > 0) {
        incrementClock(*sec, *nano);

        //Output process table every half second of simulated time

        bool flag = checkIfUserHasTerminated(count);

        if (flag) {
            //Update PCB of terminated child
        } else
            continue;

        //Check to determine if the necessary interval time has passed
        if (*nano > nextLaunch) {
            launchUser(lifeTime);
            count++;
            total++;

            //Update the nextLaunch value
            nextLaunch = iter * 1e9 + *nano;
        }
    }
    cout << "OSS PID: " << getpid() << " Terminating" << endl;
    cout << total << " user(s) were launched and terminated" << endl;
    cout << "User(s) ran for a combined total time of " << endl;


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

    shm_id = shmget(shm_key, BUFF_SZ, 0700 | IPC_CREAT);
    if (shm_id <= 0) {
        cout << "Parent:... Error in shmget" << endl;
        exit(1);
    }

    int* clock = (int*)shmat(shm_id, 0, 0);
    if (clock == nullptr) {
        cout << "Parent:... Error in shmat" << endl;
        exit(1);
    }

    return clock;
}


/*
 *  Function to increment the clock
 *  Adjust the incrementation value in this function
 */
void incrementClock(int& seconds, int& nanoseconds) {
    //Change incrementation value here!!
    nanoseconds += 1000000;

    if (nanoseconds >= 1000000000) {
        nanoseconds -= 1000000000;
        seconds++;
    }
}


/*
 *  Function to check when a user process has terminated
 */
bool checkIfUserHasTerminated(int& count) {
    int status;

    int pid = waitpid(-1, &status, WNOHANG);
    if (pid > 0) {
        count--;
        return true;
    }

    return false;
}


/*
 *  Function to launch a user process
 */
void launchUser(double lifeTime) {
    //Fork the oss process into a new user process
    pid_t userpid = fork();
    if (userpid == 0) {
        const string arg0 = "./user";
        const string arg1 = to_string(lifeTime);
        const string arg2 = to_string(5000000);
        execlp(arg0.c_str(), arg0.c_str(), arg1.c_str(), arg2.c_str(), (char*)0);

        cout << stderr << "\tExec failed, terminating..." << endl;
        exit(1);
    }
}
