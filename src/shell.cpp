#include "shell.h"
#include <iostream>
#include <algorithm> 
#include <unistd.h>
#include <sys/wait.h>
#include <cstring>
#include <sstream>
#include <fcntl.h>
#include <filesystem>
#include <cstdlib>

namespace fs = std::filesystem;
using namespace std;

vector<BackgroundJob> backgroundJobs;

vector<string> split(string& line) {
    istringstream iss(line);
    string token;
    vector<string> tokens;

    while (iss >> token)
        tokens.push_back(token);
    return tokens;
}

vector<vector<string>> splitByPipe(string& line) {
    vector<vector<string>> result;
    istringstream ss(line);
    string segment;
    while (getline(ss, segment, '|')) { 
        auto tokens = split(segment);   
        result.push_back(tokens);
    }
    return result;
}

void runPipeline(vector<vector<string>>& commands, string in, string out, bool isBackground) {
    int numCommands = commands.size();
    vector<int> pipes(2 * (numCommands - 1));

    for (int i = 0; i < numCommands - 1; ++i) {
        if (pipe(pipes.data() + i * 2) == -1) {
            perror("pipe failed");
            exit(EXIT_FAILURE);
        }
    }

    vector<pid_t> pids;
    for (int i = 0; i < numCommands; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork failed");
            exit(EXIT_FAILURE);
        }

        if (pid == 0) {
            if (i != 0) {
                dup2(pipes[(i - 1) * 2], STDIN_FILENO);
            }
            else if (!in.empty()) {
                int inFd = open(in.c_str(), O_RDONLY);
                if (inFd < 0) {
                    perror("open input file failed");
                    exit(EXIT_FAILURE);
                }
                dup2(inFd, STDIN_FILENO);
                close(inFd);
            }

            if (i != numCommands - 1) {
                dup2(pipes[i * 2 + 1], STDOUT_FILENO);
            }
            else if (!out.empty()) {
                int outFd = open(out.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                if (outFd < 0) {
                    perror("open output file failed");
                    exit(EXIT_FAILURE);
                }
                dup2(outFd, STDOUT_FILENO);
                close(outFd);
            }

            for (int fd : pipes) close(fd);
            string cmdPath = getCommandPath(commands[i]);
            if (cmdPath.empty()) exit(EXIT_FAILURE);

            vector<char*> cargs;
            for (auto& arg : commands[i])
                cargs.push_back(const_cast<char*>(arg.c_str()));
            cargs.push_back(nullptr);

            execv(cmdPath.c_str(), cargs.data());
            perror("execv failed");
            exit(EXIT_FAILURE);
        }
        else {
            pids.push_back(pid);
        }
    }

    for (int fd : pipes) close(fd);

    if (isBackground) {
        for (pid_t pid : pids) {
            backgroundJobs.push_back({pid, ""});
        }
    } else {
        for (pid_t pid : pids) {
            int status;
            waitpid(pid, &status, 0);
        }
    }
}


string findInPath(const string& command) {
    char* pathEnv = getenv("PATH");
    if (!pathEnv) return "";

    string pathStr = pathEnv;
    istringstream ss(pathStr);
    string dir;

    while (getline(ss, dir, ':')) {
        fs::path fullPath = fs::path(dir) / command;
        if (fs::exists(fullPath) && fs::is_regular_file(fullPath) &&
            access(fullPath.c_str(), X_OK) == 0) {
            return fullPath;
        }
    }
    return "";
}

string getCommandPath(const vector<string>& args) {
    if (args.empty()) return "";

    string cmdPath = args[0];
    if (cmdPath.find('/') == string::npos) {
        cmdPath = findInPath(cmdPath);
        if (cmdPath.empty()) {
            cerr << "Command not found: " << args[0] << endl;
        }
    }
    return cmdPath;
}

void processCd(vector<string>& args) {
    const char* targetDir = args.size() > 1 ? args[1].c_str() : getenv("HOME");
    if (chdir(targetDir) != 0)
        cerr << "Failed to change directory: " << targetDir << endl;
}

void checkBackgroundJobs() {
    for (auto it = backgroundJobs.begin(); it != backgroundJobs.end(); ) {
        int status;
        pid_t result = waitpid(it->pid, &status, WNOHANG);
        if (result == 0) {
            cout << "Process with id: " << it->pid << " Command: " << it->command << " Status: Running" << endl;
            ++it;
        }
        else {
            cout << "Process with id: " << it->pid << " Command: " << it->command << " Status: Finished" << endl;
            it = backgroundJobs.erase(it);
        }
    }
}

