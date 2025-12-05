#pragma once

#include <vector>

struct Process {
    int pid;            
    int arrivalTime;     
    int burstTime;       
    int priority=0;        // smaller number = higher priority

    int remainingTime;   // for preemptive/RR
    int completionTime;  
    int turnaroundTime;  
    int waitingTime;     
};

struct GanttBlock {
    int pid;        // -1 = IDLE
    int startTime;
    int endTime;

    GanttBlock(int p = -1, int s = 0, int e = 0)
        : pid(p), startTime(s), endTime(e) {}
};

// Scheduling algorithms
void fcfs(std::vector<Process>& processes,
          std::vector<GanttBlock>& blocks);

void shortestJobFirst(std::vector<Process>& processes,
                      std::vector<GanttBlock>& blocks,
                      bool isPreemptive);

void priorityScheduling(std::vector<Process>& processes,
                        std::vector<GanttBlock>& blocks,
                        bool isPreemptive);

void roundRobin(std::vector<Process>& processes,
                std::vector<GanttBlock>& blocks,
                int quantum);

// Output helpers
void printGanttChart(const std::vector<GanttBlock>& blocks);
void printResults(const std::vector<Process>& processes);
