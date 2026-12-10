#include <pvm/logging/Logger.hpp>
#include <cerrno>
#include <pvm/sbell/Process.hpp>

#include <unistd.h>
#include <sys/wait.h>

#include <stdexcept>
#include <vector>

using namespace std;

namespace pvm {

ProcessResult Process::run(const vector<string>& args) {
    LogSpan process("process.sbell", LogLevel::Info);
    if (args.empty()) {
        throw runtime_error("No command provided");
    }

    int pipefd[2];

    if (pipe(pipefd) == -1) {
        throw runtime_error("Failed to create pipe");
    }

    pid_t pid = fork();

    if (pid == -1) {
        close(pipefd[0]);
        close(pipefd[1]);

        throw runtime_error("Failed to fork process");
    }

    if (pid == 0) {
        // Child process

        close(pipefd[0]);

        dup2(pipefd[1], STDOUT_FILENO);
        dup2(pipefd[1], STDERR_FILENO);

        close(pipefd[1]);

        vector<char*> argv;

        for (const string& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }

        argv.push_back(nullptr);

        execvp(argv[0], argv.data());

        _exit(127);
    }

    // Parent process

    close(pipefd[1]);

    string output;
    char buffer[4096];

    ssize_t bytesRead;

    int readError = 0;
    while (true) {
        bytesRead = read(pipefd[0], buffer, sizeof(buffer));
        if (bytesRead < 0 && errno == EINTR) continue;
        if (bytesRead < 0) readError = errno;
        if (bytesRead <= 0) break;
        output.append(buffer, bytesRead);
    }

    close(pipefd[0]);

    int status = 0;
    pid_t waited;
    do { waited = waitpid(pid, &status, 0); } while (waited < 0 && errno == EINTR);

    if (waited == -1) {
        throw runtime_error("Failed to wait for process");
    }

    int exitCode = -1;

    if (WIFEXITED(status)) {
        exitCode = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status)) {
        exitCode = 128 + WTERMSIG(status);
    }

    if (readError) throw runtime_error("Failed to read sbell output");
    process.finish(exitCode == 0 ? "success" : "failed",
        {{"process_exit_code", exitCode}, {"response_bytes", output.size()},
         {"signal", WIFSIGNALED(status) ? WTERMSIG(status) : 0}});
    return {
        output,
        exitCode
    };
}

}
