// main.cpp
#include <iostream>
#include <limits>
#include <vector>
#include <string>
#include "scheduling.h"

using namespace std;

int main() {
    int choice = 0;
    bool isPreemptive = false;

    //choose algorithm 

    do {
        cout << "Which Scheduling Algorithm do you want to use?\n"
             << "1. First Come First Serve (FCFS)\n"
             << "2. Shortest Job First (SJF)\n"
             << "3. Priority Scheduling\n"
             << "4. Round Robin\n"
             << "Enter your choice (1-4): ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "\nPlease enter a NUMBER between 1 and 4.\n\n";
            choice = 0;
            continue;
        }

        if (choice == 2 || choice == 3) {
            cout << "Preemptive? (1 for Yes, 0 for No): ";
            cin >> isPreemptive;
        }

        if (choice < 1 || choice > 4) {
            cout << "Invalid choice, please enter a number from 1-4!\n\n";
        }
    } while (choice < 1 || choice > 4);

    int quantum = 0;
    if (choice == 4) {
        cout << "Enter time quantum: ";
        cin >> quantum;
    }

    cout << "Enter number of processes: ";
    int n;
    cin >> n;

    vector<Process> processes(n);
    vector<GanttBlock> ganttChart;

    //Input

    for (int i = 0; i < n; i++) {
        processes[i].pid = i + 1;

        if (choice == 3) {
            cout << "For Process " << processes[i].pid
                 << ", enter Arrival Time, Burst Time, and Priority: ";
            cin >> processes[i].arrivalTime
                >> processes[i].burstTime
                >> processes[i].priority;
        } else {
            cout << "For Process " << processes[i].pid
                 << ", enter Arrival Time and Burst Time: ";
            cin >> processes[i].arrivalTime
                >> processes[i].burstTime;
        }
    }

    // Run chosen algorithm 
    switch (choice) {
        case 1:
            fcfs(processes, ganttChart);
            break;
        case 2:
            shortestJobFirst(processes, ganttChart, isPreemptive);
            break;
        case 3:
            priorityScheduling(processes, ganttChart, isPreemptive);
            break;
        case 4:
            roundRobin(processes, ganttChart, quantum);
            break;
        default:
            cout << "Invalid choice.\n";
            return 0;
    }


    printGanttChart(ganttChart);
    printResults(processes);

    return 0;
}
