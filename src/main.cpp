#include "shell.h"
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;

/*
ANSWER TO QUESTION 3:

An anonymous pipe is an IPC channel between related processes. Like a tube where we send information from one side and it comes out from another.
It exists only while the processes are running and disappears once they terminate. 
Pipes are unnamed, so the communicating processes must already know about each other and use the pipe directly. 

A named pipe allows communication between unrelated processes by giving the pipe a unique name in the file system. 
They're special files and exist until manually deleted and any process that knows its name can access it.
*/



int main() {
    string input;
    while (true) {

        string in, out;
        bool isBackground = false;
        cout << "$";
        getline(cin, input);

        if (input == "exit") break;
        if (input == "myjobs") {
            checkBackgroundJobs();
            continue;
        }

        if (input.empty()) continue;

        auto commands = splitByPipe(input);

        if (commands.empty() || commands[0].empty()) continue;

        auto& lastCmd = commands.back();
        if (!lastCmd.empty() && lastCmd.back() == "&") {
            isBackground = true;
            lastCmd.pop_back();
        }

        for (size_t i = 0; i < lastCmd.size(); ++i) {
            if (lastCmd[i] == "<" && i + 1 < lastCmd.size()) {
                in = lastCmd[i + 1];
                lastCmd.erase(lastCmd.begin() + i, lastCmd.begin() + i + 2);
                i--;
            }
            else if (lastCmd[i] == ">" && i + 1 < lastCmd.size()) {
                out = lastCmd[i + 1];
                lastCmd.erase(lastCmd.begin() + i, lastCmd.begin() + i + 2);
                i--;
            }
        }

        if (commands.size() == 1 && commands[0][0] == "cd") {
            processCd(commands[0]);
            continue;
        }

        runPipeline(commands, in, out, isBackground);
    }
    return 0;
}

