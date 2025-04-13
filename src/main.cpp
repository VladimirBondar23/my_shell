#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstring>
#include <vector>
#include <string>
#include <sstream>
#include <filesystem>
#include <cstdlib>

namespace fs = std::filesystem;
using namespace std;

// Structure to store background process information
struct BackgroundJob{
    pid_t pid;
    string command;
};

// Vector to track running background jobs
vector<BackgroundJob> backgroundJobs;

// Function to split the input line into tokens (command + arguments)
vector <string> split (string& line){
    istringstream iss (line);
    string token;
    vector<string> tokens;

    while (iss >> token)
        tokens.push_back(token);
    return tokens;
}

// Looks for a command in the system's PATH and returns full path if found
std::string findInPath(const std::string &command) {
    char* pathEnv = getenv("PATH");   // Get PATH environment variable
    if (!pathEnv) return "";          // If PATH not set, return empty

    string pathStr = pathEnv;         
    istringstream ss(pathStr);      
    string dir;

    while (getline(ss, dir, ':')) {   // For each directory in PATH
        fs::path fullPath = fs::path(dir) / command; // Combine dir + command
        if (fs::exists(fullPath) && fs::is_regular_file(fullPath) &&
            access(fullPath.c_str(), X_OK) == 0) {   
            return fullPath;
        }
    }
    return "";  // Not found
}

// Determines the full path of the command using findInPath if needed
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

// Handles the 'cd' command using chdir
void processCd(vector<string>& args){
    const char* targetDir = args.size() > 1? args[1].c_str() : getenv("HOME"); // If no target given, go to HOME
    if (chdir(targetDir) != 0)
        cerr << "Failed to change directory: " << targetDir << endl;
}

// Checks background jobs and updates their status
void checkBackgroundJobs(){
    for (auto it = backgroundJobs.begin(); it != backgroundJobs.end();){
        int status;
        pid_t result = waitpid(it->pid, &status, WNOHANG); 
        if (result == 0){
            // Process still running
            cout << "Process with id: " << it->pid << " Command: " << it->command << " Status: Running" << endl;
            it++;
        }
        else{
            // Process finished
            cout << "Process with id: " << it->pid << " Command: " << it->command << " Status: Finished" << endl;
            it = backgroundJobs.erase(it); // Remove from list
        }
    }
}

int main(){
    string input;
    while (true)
    {
        bool isBackground = false;  // Flag to track '&' (background) execution
        cout << "$";
        getline(cin,input);       

        if (input == "exit") break; 
        if (input == "myjobs") {    
            checkBackgroundJobs();
            continue;
        }

        auto args = split(input);   
        if (args.empty()) continue;

        // Check if command should be run in background
        if (args.back() == "&"){
            isBackground = true;
            args.pop_back();        // Remove '&' from arguments
        }

        // Handle 'cd' command separately
        if (args[0] == "cd"){
            processCd(args);
            continue;
        }

        string cmdPath = getCommandPath(args); // Get full path of command
        if (cmdPath.empty()) continue;         // Command not found

        pid_t pid = fork();    
        if (pid < 0) {
            perror("fork failed"); 
            continue;
        }

        if (pid == 0){
            // Child process
            vector<char*> cargs;
            for (auto &arg : args)
                cargs.push_back(const_cast<char*>(arg.c_str())); // Convert strings to C-style char*
            cargs.push_back(nullptr); 
            execv(cmdPath.c_str(), cargs.data()); 
            perror("execv failed"); 
        }

        else{
            // Parent process
            if (isBackground)
                backgroundJobs.push_back({pid, input}); // Store background job info
            else{
                int status;
                wait(&status); 
            }
        }
    }
    return 0;
}
