#pragma once

#include <string>
#include <vector>

using namespace std;

struct ProcessResult {
    string output;
    int exitCode;
};

class Process {
public:
    static ProcessResult run(const vector<string>& args);
};
