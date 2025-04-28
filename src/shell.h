#pragma once

#include <string>
#include <vector>
#include <sys/types.h>



struct BackgroundJob {
    pid_t pid;
    std::string command;
};

extern std::vector<BackgroundJob> backgroundJobs;
std::vector<std::vector<std::string>> splitByPipe(std::string& line);
std::vector<std::string> split(std::string& line);
std::string findInPath(const std::string& command);
void runCommand(std::string input, std::vector<std::string> args, std::string in, std::string out, bool isBackground);
std::string getCommandPath(const std::vector<std::string>& args);
void processCd(std::vector<std::string>& args);
void checkBackgroundJobs();
void runPipeline(std::vector<std::vector<std::string>>& commands, std::string in, std::string out, bool isBackground);