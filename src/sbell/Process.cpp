#include <pvm/sbell/Process.hpp>
#include <pvm/logging/Logger.hpp>
#include <pvm/core/Error.hpp>

#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <memory>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace pvm {
namespace {
// Only the parent thread runs the scheduler. Handlers set a flag; cleanup and
// logging happen in ordinary C++ code, never in a signal handler.
volatile sig_atomic_t interrupted = 0;
void interruptHandler(int signal) { if (!interrupted) interrupted = signal; }
struct InterruptGuard {
    struct sigaction oldInt{}, oldTerm{}, oldHup{};
    InterruptGuard() {
        interrupted = 0;
        struct sigaction action{};
        action.sa_handler = interruptHandler;
        ::sigemptyset(&action.sa_mask);
        if (::sigaction(SIGINT, &action, &oldInt))
            throw std::runtime_error("Cannot install process interrupt handler");
        if (::sigaction(SIGTERM, &action, &oldTerm)) {
            ::sigaction(SIGINT, &oldInt, nullptr);
            throw std::runtime_error("Cannot install process termination handler");
        }
        if (::sigaction(SIGHUP, &action, &oldHup)) {
            ::sigaction(SIGINT, &oldInt, nullptr);
            ::sigaction(SIGTERM, &oldTerm, nullptr);
            throw std::runtime_error("Cannot install process hangup handler");
        }
    }
    ~InterruptGuard() {
        ::sigaction(SIGINT, &oldInt, nullptr);
        ::sigaction(SIGTERM, &oldTerm, nullptr);
        ::sigaction(SIGHUP, &oldHup, nullptr);
    }
};
void checkInterrupted() {
    if (interrupted) throw ProcessInterrupted(interrupted);
}
struct Fd {
    int value = -1;
    ~Fd() { if (value >= 0) ::close(value); }
};
struct Child {
    pid_t pid = -1;
    int pipe = -1, status = 0;
    bool reaped = false;
    std::string output;
    std::unique_ptr<LogSpan> span;
    ~Child() {
        if (pipe >= 0) ::close(pipe);
        if (pid > 0) {
            // Each job has its own process group, including helper descendants.
            // Never leave a running query/zombie after a batch exception.
            ::kill(-pid, SIGKILL);
            if (!reaped) {
                int ignored;
                while (::waitpid(pid, &ignored, 0) < 0 && errno == EINTR) {}
            }
            if (span) span->finish("cancelled", {{"reason", "batch_aborted"}});
        }
    }
};
struct SpawnActions {
    posix_spawn_file_actions_t actions;
    posix_spawnattr_t attributes;
    SpawnActions() {
        if (::posix_spawn_file_actions_init(&actions)) throw std::runtime_error("Cannot initialize spawn actions");
        if (::posix_spawnattr_init(&attributes)) {
            ::posix_spawn_file_actions_destroy(&actions);
            throw std::runtime_error("Cannot initialize spawn attributes");
        }
    }
    ~SpawnActions() {
        ::posix_spawn_file_actions_destroy(&actions);
        ::posix_spawnattr_destroy(&attributes);
    }
};
int aboveStdio(int fd) {
    if (fd > STDERR_FILENO) return fd;
    int moved = ::fcntl(fd, F_DUPFD_CLOEXEC, 3);
    ::close(fd);
    return moved;
}
void spawn(Child& child, const std::vector<std::string>& args) {
    int pipes[2];
    if (::pipe2(pipes, O_CLOEXEC)) throw std::runtime_error("Failed to create process pipe");
    Fd readEnd, writeEnd;
    readEnd.value = aboveStdio(pipes[0]);
    writeEnd.value = aboveStdio(pipes[1]);
    if (readEnd.value < 0 || writeEnd.value < 0) throw std::runtime_error("Cannot allocate process descriptors");
    int flags = ::fcntl(readEnd.value, F_GETFL);
    if (flags < 0 || ::fcntl(readEnd.value, F_SETFL, flags | O_NONBLOCK))
        throw std::runtime_error("Cannot configure process pipe");

    std::vector<char*> argv;
    for (const auto& arg : args) argv.push_back(const_cast<char*>(arg.c_str()));
    argv.push_back(nullptr);
    SpawnActions setup;
    if (::posix_spawn_file_actions_adddup2(&setup.actions, writeEnd.value, STDOUT_FILENO)
        || ::posix_spawn_file_actions_adddup2(&setup.actions, writeEnd.value, STDERR_FILENO)
        || ::posix_spawn_file_actions_addclose(&setup.actions, readEnd.value)
        || ::posix_spawn_file_actions_addclose(&setup.actions, writeEnd.value)
        || ::posix_spawnattr_setpgroup(&setup.attributes, 0)
        || ::posix_spawnattr_setflags(&setup.attributes, POSIX_SPAWN_SETPGROUP))
        throw std::runtime_error("Cannot configure process spawn");
    pid_t pid;
    int error = ::posix_spawnp(&pid, argv[0], &setup.actions, &setup.attributes, argv.data(), environ);
    if (error) {
        child.span->finish("failed", {{"spawn_errno", error}});
        if (error == ENOENT) throw std::runtime_error("'sbell' executable not found in PATH");
        throw std::runtime_error("Cannot start sbell process (errno " + std::to_string(error) + ")");
    }
    child.pid = pid;
    child.pipe = readEnd.value;
    readEnd.value = -1;
}
void drain(Child& child) {
    // Bounded per-visit reads prevent one verbose response starving others.
    char buffer[8192];
    for (unsigned pass = 0; pass < 8; ++pass) {
        ssize_t n = ::read(child.pipe, buffer, sizeof(buffer));
        if (n > 0) { child.output.append(buffer, n); continue; }
        if (n == 0) { ::close(child.pipe); child.pipe = -1; return; }
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) return;
        child.span->finish("failed", {{"error_type", "output_read"}});
        throw std::runtime_error("Failed to read sbell output");
    }
}
}

ProcessResult Process::run(const std::vector<std::string>& args) {
    auto results = runBatch({args}, 1);
    return std::move(results.front());
}

std::vector<ProcessResult> Process::runBatch(
    const std::vector<std::vector<std::string>>& commands,
    std::size_t concurrency, const Started& started, const Finished& finished
) {
    if (concurrency < 1 || concurrency > 6) throw std::runtime_error("Query concurrency must be between 1 and 6");
    for (const auto& args : commands)
        if (args.empty() || args[0].empty()) throw std::runtime_error("No command provided");
    InterruptGuard interrupts; // Outlives child guards so cancellation cleanup runs first.
    std::vector<ProcessResult> results(commands.size());
    std::vector<std::unique_ptr<Child>> active(commands.size());
    std::size_t next = 0, running = 0, complete = 0;
    while (complete < commands.size()) {
        checkInterrupted();
        while (next < commands.size() && running < concurrency) {
            checkInterrupted();
            auto i = next++;
            auto parent = started ? started(i) : Logger::instance().currentSpan;
            active[i] = std::make_unique<Child>();
            active[i]->span = std::make_unique<LogSpan>("process.sbell", LogLevel::Info,
                LogFields{{"query_index", i}}, parent);
            spawn(*active[i], commands[i]);
            ++running;
        }
        std::vector<pollfd> fds;
        std::vector<std::size_t> indexes;
        for (std::size_t i = 0; i < active.size(); ++i) {
            if (active[i] && active[i]->pipe >= 0) {
                fds.push_back({active[i]->pipe, POLLIN, 0});
                indexes.push_back(i);
            }
        }
        // Also reap processes that closed stdout before exiting. A timer is
        // needed in that case, but ordinary data/EOF wakes poll immediately.
        int ready = ::poll(fds.data(), fds.size(), 10);
        checkInterrupted();
        if (ready < 0 && errno != EINTR) throw std::runtime_error("Failed to poll sbell output");
        if (ready > 0) {
            for (std::size_t i = 0; i < fds.size(); ++i) {
                if (fds[i].revents & POLLNVAL) throw std::runtime_error("Invalid sbell output descriptor");
                if (fds[i].revents & (POLLIN | POLLHUP | POLLERR)) drain(*active[indexes[i]]);
            }
        }
        for (std::size_t i = 0; i < active.size(); ++i) {
            if (!active[i]) continue;
            Child& child = *active[i];
            if (!child.reaped) {
                pid_t pid;
                do { pid = ::waitpid(child.pid, &child.status, WNOHANG); } while (pid < 0 && errno == EINTR);
                if (pid < 0) {
                    child.span->finish("failed", {{"error_type", "process_wait"}});
                    throw std::runtime_error("Failed to wait for sbell process");
                }
                child.reaped = pid == child.pid;
            }
            if (!child.reaped || child.pipe >= 0) continue;
            int signal = WIFSIGNALED(child.status) ? WTERMSIG(child.status) : 0;
            int exitCode = WIFEXITED(child.status) ? WEXITSTATUS(child.status) : 128 + signal;
            results[i] = {std::move(child.output), exitCode, signal};
            child.span->finish(exitCode == 0 ? "success" : "failed",
                {{"process_exit_code", exitCode}, {"response_bytes", results[i].output.size()}, {"signal", signal}});
            child.pid = -1; // Already reaped; do not kill a completed process group.
            active[i].reset();
            --running;
            ++complete;
            if (finished) finished(i, results[i]);
        }
    }
    checkInterrupted();
    return results;
}
}
