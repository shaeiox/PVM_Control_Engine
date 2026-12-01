#pragma once

#include <string>
#include <vector>

using namespace std;

class CliApp {
public:
    // Parses the arguments, runs the matching command
    // and returns the exit code.
    int run(int argc, char* argv[]);

private:
    int runSbellCommand(const vector<string>& args);
    int unknownCommand(const string& name);
};
