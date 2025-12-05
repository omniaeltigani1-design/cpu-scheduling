#include "scheduling.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <queue>
#include <string>
#include <climits>

using namespace std;

// merge consecutive Gantt blocks 

static void compressBlocks(vector<GanttBlock>& blocks) {
    if (blocks.empty()) return;

    vector<GanttBlock> merged;
    merged.push_back(blocks[0]);

    for (size_t i = 1; i < blocks.size(); ++i) {
        if (blocks[i].pid == merged.back().pid &&
            blocks[i].startTime == merged.back().endTime) {
            merged.back().endTime = blocks[i].endTime;
        } else {
            merged.push_back(blocks[i]);
        }
    }
    blocks.swap(merged);
}

// ================= Gantt chart printing =================

void printGanttChart(const vector<GanttBlock>& blocks) {
    if (blocks.empty()) return;

    cout << "\nGantt Chart:\n\n";

    // ---------- Top bar ----------
    cout << " ";
    for (const auto& b : blocks) {
        int width = b.endTime - b.startTime;   // real duration
        for (int i = 0; i < width; ++i)
            cout << "--";
        cout << " ";
    }
    cout << '\n';

    // ---------- Process labels (simple left-aligned) ----------
    cout << "|";
    for (const auto& b : blocks) {
        int width = b.endTime - b.startTime;
        int insideWidth = width * 2;           // characters inside block

        string label = "P" + to_string(b.pid);
        int len = static_cast<int>(label.size());

        // If label longer than block, truncate; otherwise pad on the right
        if (len > insideWidth) {
            cout << label.substr(0, insideWidth);
        } else {
            cout << label;
            for (int i = 0; i < insideWidth - len; ++i)
                cout << " ";
        }

        cout << "|";
    }
    cout << '\n';

    // ---------- Bottom bar ----------
    cout << " ";
    for (const auto& b : blocks) {
        int width = b.endTime - b.startTime;
        for (int i = 0; i < width; ++i)
            cout << "--";
        cout << " ";
    }
    cout << '\n';

    // ---------- Time markers ----------
    cout << blocks.front().startTime;   // first start time

    for (const auto& b : blocks) {
        int width = b.endTime - b.startTime;

        // skip dashes (2*width) + the space we printed after each block
        int totalChars = width * 2 + 1;
        int digits = static_cast<int>(to_string(b.endTime).size());
        int spaces = totalChars - digits;

        if (spaces < 0) spaces = 0;

        for (int i = 0; i < spaces; ++i)
            cout << " ";
        cout << b.endTime;
    }
    cout << '\n';
}




// ================= Results printing (WT, TAT, averages) =================

void printResults(const vector<Process>& processes) {
    vector<Process> p = processes;
    sort(p.begin(), p.end(), [](const Process& a, const Process& b) {
        return a.pid < b.pid;
    });

    double totalWT = 0.0, totalTAT = 0.0;

    cout << "PID\tAT\tBT\tPrio\tWT\tTT\n";
    for (const auto& pr : p) {
        cout << pr.pid << "\t"
             << pr.arrivalTime << "\t"
             << pr.burstTime << "\t"
             << pr.priority << "\t"
             << pr.waitingTime << "\n"
             << pr.turnaroundTime << "\t";
        totalWT  += pr.waitingTime;
        totalTAT += pr.turnaroundTime;
    }

    cout << fixed << setprecision(2);
    cout << "\nAverage Waiting Time    = "
         << (totalWT / p.size()) << "\n";
    cout << "Average Turnaround Time = "
         << (totalTAT / p.size()) << "\n\n";
}

// ================= FCFS =================

void fcfs(vector<Process>& processes,
          vector<GanttBlock>& blocks) {
    // sort by arrival, then PID
    sort(processes.begin(), processes.end(),
         [](const Process& a, const Process& b) {
             if (a.arrivalTime == b.arrivalTime)
                 return a.pid < b.pid;
             return a.arrivalTime < b.arrivalTime;
         });

    int time = 0;

    for (auto& p : processes) {
        if (time < p.arrivalTime) {
            // idle until this process arrives
            blocks.emplace_back(-1, time, p.arrivalTime);
            time = p.arrivalTime;
        }

        blocks.emplace_back(p.pid, time, time + p.burstTime);
        time += p.burstTime;

        p.completionTime = time;
        p.turnaroundTime = p.completionTime - p.arrivalTime;
        p.waitingTime = p.turnaroundTime - p.burstTime;
    }

    compressBlocks(blocks);
}

// ================= SJF (non-preemptive + preemptive) =================

void shortestJobFirst(vector<Process>& processes,
                      vector<GanttBlock>& blocks,
                      bool isPreemptive) {
    int n = (int)processes.size();

    // reset per-run fields
    for (auto& p : processes) {
        p.remainingTime = p.burstTime;
        p.completionTime = p.turnaroundTime = p.waitingTime = 0;
    }

    int time = 0;
    int completed = 0;

    if (!isPreemptive) {
        // ---------- Non-preemptive SJF ----------

        vector<bool> done(n, false);

        while (completed < n) {
            int idx = -1;

            for (int i = 0; i < n; ++i) {
                if (!done[i] && processes[i].arrivalTime <= time) {
                    if (idx == -1 ||
                        processes[i].burstTime < processes[idx].burstTime ||
                        (processes[i].burstTime == processes[idx].burstTime &&
                         processes[i].arrivalTime < processes[idx].arrivalTime) ||
                        (processes[i].burstTime == processes[idx].burstTime &&
                         processes[i].arrivalTime == processes[idx].arrivalTime &&
                         processes[i].pid < processes[idx].pid)) {
                        idx = i;
                    }
                }
            }

            if (idx == -1) {
                // idle until next arrival
                int nextArrival = INT_MAX;
                for (int i = 0; i < n; ++i) {
                    if (!done[i])
                        nextArrival = min(nextArrival, processes[i].arrivalTime);
                }
                if (nextArrival == INT_MAX) break; // safety
                blocks.emplace_back(-1, time, nextArrival);
                time = nextArrival;
                continue;
            }

            // run process idx to completion
            blocks.emplace_back(processes[idx].pid, time,
                                time + processes[idx].burstTime);
            time += processes[idx].burstTime;

            done[idx] = true;
            completed++;

            processes[idx].completionTime = time;
            processes[idx].turnaroundTime =
                time - processes[idx].arrivalTime;
            processes[idx].waitingTime =
                processes[idx].turnaroundTime - processes[idx].burstTime;
        }
    } else {
        // ---------- Preemptive SJF (SRTF) ----------

        vector<bool> finished(n, false);
        int currentIdx = -1;     // index of current process, -1 = idle
        int blockStart = 0;

        while (completed < n) {
            int idx = -1;

            // choose process with smallest remaining time (with tie-breaking)
            for (int i = 0; i < n; ++i) {
                if (!finished[i] &&
                    processes[i].arrivalTime <= time &&
                    processes[i].remainingTime > 0) {

                    if (idx == -1 ||
                        processes[i].remainingTime < processes[idx].remainingTime ||
                        (processes[i].remainingTime ==
                             processes[idx].remainingTime &&
                         processes[i].arrivalTime <
                             processes[idx].arrivalTime) ||
                        (processes[i].remainingTime ==
                             processes[idx].remainingTime &&
                         processes[i].arrivalTime ==
                             processes[idx].arrivalTime &&
                         processes[i].pid < processes[idx].pid)) {
                        idx = i;
                    }
                }
            }

            if (idx == -1) {
                // no ready process -> idle
                if (currentIdx != -1) {
                    blocks.emplace_back(processes[currentIdx].pid,
                                        blockStart, time);
                    currentIdx = -1;
                }
                time++;
                continue;
            }

            // context switch?
            if (currentIdx != idx) {
                if (currentIdx != -1) {
                    blocks.emplace_back(processes[currentIdx].pid,
                                        blockStart, time);
                }
                currentIdx = idx;
                blockStart = time;
            }

            // execute 1 time unit
            processes[idx].remainingTime--;
            time++;

            if (processes[idx].remainingTime == 0) {
                finished[idx] = true;
                completed++;

                processes[idx].completionTime = time;
                processes[idx].turnaroundTime =
                    time - processes[idx].arrivalTime;
                processes[idx].waitingTime =
                    processes[idx].turnaroundTime - processes[idx].burstTime;
            }
        }

        // close last running block
        if (currentIdx != -1) {
            blocks.emplace_back(processes[currentIdx].pid, blockStart, time);
        }
    }

    compressBlocks(blocks);
}

// ================= Priority Scheduling (non-preemptive + preemptive) =================

void priorityScheduling(vector<Process>& processes,
                        vector<GanttBlock>& blocks,
                        bool isPreemptive) {
    int n = (int)processes.size();

    // reset per-run fields
    for (auto& p : processes) {
        p.remainingTime = p.burstTime;
        p.completionTime = p.turnaroundTime = p.waitingTime = 0;
    }

    int time = 0;
    int completed = 0;

    if (!isPreemptive) {
        // ---------- Non-preemptive Priority ----------

        vector<bool> done(n, false);

        while (completed < n) {
            int idx = -1;

            // smaller priority value = higher priority
            for (int i = 0; i < n; ++i) {
                if (!done[i] && processes[i].arrivalTime <= time) {
                    if (idx == -1 ||
                        processes[i].priority < processes[idx].priority ||
                        (processes[i].priority == processes[idx].priority &&
                         processes[i].arrivalTime <
                             processes[idx].arrivalTime) ||
                        (processes[i].priority == processes[idx].priority &&
                         processes[i].arrivalTime ==
                             processes[idx].arrivalTime &&
                         processes[i].pid < processes[idx].pid)) {
                        idx = i;
                    }
                }
            }

            if (idx == -1) {
                int nextArrival = INT_MAX;
                for (int i = 0; i < n; ++i) {
                    if (!done[i])
                        nextArrival = min(nextArrival,
                                          processes[i].arrivalTime);
                }
                if (nextArrival == INT_MAX) break;
                blocks.emplace_back(-1, time, nextArrival);
                time = nextArrival;
                continue;
            }

            blocks.emplace_back(processes[idx].pid,
                                time, time + processes[idx].burstTime);
            time += processes[idx].burstTime;

            done[idx] = true;
            completed++;

            processes[idx].completionTime = time;
            processes[idx].turnaroundTime =
                time - processes[idx].arrivalTime;
            processes[idx].waitingTime =
                processes[idx].turnaroundTime - processes[idx].burstTime;
        }
    } else {
        // ---------- Preemptive Priority ----------

        vector<bool> finished(n, false);
        int currentIdx = -1;
        int blockStart = 0;

        while (completed < n) {
            int idx = -1;

            for (int i = 0; i < n; ++i) {
                if (!finished[i] &&
                    processes[i].arrivalTime <= time &&
                    processes[i].remainingTime > 0) {

                    if (idx == -1 ||
                        processes[i].priority < processes[idx].priority ||
                        (processes[i].priority == processes[idx].priority &&
                         processes[i].arrivalTime <
                             processes[idx].arrivalTime) ||
                        (processes[i].priority == processes[idx].priority &&
                         processes[i].arrivalTime ==
                             processes[idx].arrivalTime &&
                         processes[i].pid < processes[idx].pid)) {
                        idx = i;
                    }
                }
            }

            if (idx == -1) {
                // idle
                if (currentIdx != -1) {
                    blocks.emplace_back(processes[currentIdx].pid,
                                        blockStart, time);
                    currentIdx = -1;
                }
                time++;
                continue;
            }

            if (currentIdx != idx) {
                if (currentIdx != -1) {
                    blocks.emplace_back(processes[currentIdx].pid,
                                        blockStart, time);
                }
                currentIdx = idx;
                blockStart = time;
            }

            processes[idx].remainingTime--;
            time++;

            if (processes[idx].remainingTime == 0) {
                finished[idx] = true;
                completed++;

                processes[idx].completionTime = time;
                processes[idx].turnaroundTime =
                    time - processes[idx].arrivalTime;
                processes[idx].waitingTime =
                    processes[idx].turnaroundTime - processes[idx].burstTime;
            }
        }

        if (currentIdx != -1) {
            blocks.emplace_back(processes[currentIdx].pid, blockStart, time);
        }
    }

    compressBlocks(blocks);
}

// ================= Round Robin =================

void roundRobin(vector<Process>& processes,
                vector<GanttBlock>& blocks,
                int quantum) {
    int n = (int)processes.size();
    if (n == 0 || quantum <= 0) return;

    // reset fields
    for (auto& p : processes) {
        p.remainingTime = p.burstTime;
        p.completionTime = p.turnaroundTime = p.waitingTime = 0;
    }

    // we keep original 'processes' order, and create an index array sorted by arrival
    vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;

    sort(order.begin(), order.end(),
         [&](int a, int b) {
             if (processes[a].arrivalTime == processes[b].arrivalTime)
                 return processes[a].pid < processes[b].pid;
             return processes[a].arrivalTime < processes[b].arrivalTime;
         });

    queue<int> q;      // indices into 'processes'
    int time = 0;
    int completed = 0;
    int next = 0;      // index into 'order'

    // initial idle if first arrival > 0
    if (next < n && processes[order[next]].arrivalTime > time) {
        blocks.emplace_back(-1, time, processes[order[next]].arrivalTime);
        time = processes[order[next]].arrivalTime;
    }

    // push all that arrived at 'time'
    while (next < n && processes[order[next]].arrivalTime <= time) {
        q.push(order[next]);
        next++;
    }

    while (completed < n) {
        if (q.empty()) {
            // idle until next arrival
            if (next < n &&
                time < processes[order[next]].arrivalTime) {
                blocks.emplace_back(-1, time,
                                    processes[order[next]].arrivalTime);
                time = processes[order[next]].arrivalTime;
                while (next < n &&
                       processes[order[next]].arrivalTime <= time) {
                    q.push(order[next]);
                    next++;
                }
            } else {
                break;
            }
            continue;
        }

        int idx = q.front();
        q.pop();

        int exec = min(quantum, processes[idx].remainingTime);

        blocks.emplace_back(processes[idx].pid, time, time + exec);
        time += exec;
        processes[idx].remainingTime -= exec;

        // add new arrivals during this slice
        while (next < n &&
               processes[order[next]].arrivalTime <= time) {
            q.push(order[next]);
            next++;
        }

        if (processes[idx].remainingTime == 0) {
            completed++;
            processes[idx].completionTime = time;
            processes[idx].turnaroundTime =
                time - processes[idx].arrivalTime;
            processes[idx].waitingTime =
                processes[idx].turnaroundTime - processes[idx].burstTime;
        } else {
            q.push(idx);
        }
    }

    compressBlocks(blocks);
}
