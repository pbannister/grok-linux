#include "util/process.h"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

namespace intent {

namespace {

std::error_code current_error() {
    return std::error_code(0 == errno ? static_cast<int>(std::errc::io_error) : errno,
                           std::generic_category());
}

void close_fd(int i_fd) {
    if (0 <= i_fd) {
        ::close(i_fd);
    }
}

void drain_fd(int& i_fd, std::string& s_output) {
    if (0 > i_fd) {
        return;
    }
    char a_buffer[4096];
    for (;;) {
        const ssize_t i_bytes = ::read(i_fd, a_buffer, sizeof(a_buffer));
        if (0 < i_bytes) {
            s_output.append(a_buffer, static_cast<size_t>(i_bytes));
            continue;
        }
        if (0 == i_bytes) {
            close_fd(i_fd);
            i_fd = -1;
            return;
        }
        if (EINTR == errno) {
            continue;
        }
        if (EAGAIN == errno || EWOULDBLOCK == errno) {
            return;
        }
        close_fd(i_fd);
        i_fd = -1;
        return;
    }
}

} // namespace

process_result_o process_run_argv(const std::vector<std::string>& list_arguments,
                                  int i_timeout_ms) {
    process_result_o result;
    if (list_arguments.empty()) {
        result.error = std::make_error_code(std::errc::invalid_argument);
        return result;
    }

    int a_pipe_output[2] = {-1, -1};
    int a_pipe_error[2] = {-1, -1};
    if (0 != ::pipe(a_pipe_output)) {
        result.error = current_error();
        return result;
    }
    if (0 != ::pipe(a_pipe_error)) {
        result.error = current_error();
        close_fd(a_pipe_output[0]);
        close_fd(a_pipe_output[1]);
        return result;
    }

    const pid_t i_child = ::fork();
    if (0 > i_child) {
        result.error = current_error();
        close_fd(a_pipe_output[0]);
        close_fd(a_pipe_output[1]);
        close_fd(a_pipe_error[0]);
        close_fd(a_pipe_error[1]);
        return result;
    }
    if (0 == i_child) {
        ::dup2(a_pipe_output[1], STDOUT_FILENO);
        ::dup2(a_pipe_error[1], STDERR_FILENO);
        const int i_null = ::open("/dev/null", O_RDONLY);
        if (0 <= i_null) {
            ::dup2(i_null, STDIN_FILENO);
            ::close(i_null);
        }
        close_fd(a_pipe_output[0]);
        close_fd(a_pipe_output[1]);
        close_fd(a_pipe_error[0]);
        close_fd(a_pipe_error[1]);
        std::vector<char*> list_argv;
        list_argv.reserve(list_arguments.size() + 1);
        for (const std::string& s_argument : list_arguments) {
            list_argv.push_back(const_cast<char*>(s_argument.c_str()));
        }
        list_argv.push_back(nullptr);
        ::execvp(list_argv[0], list_argv.data());
        ::_exit(127);
    }

    close_fd(a_pipe_output[1]);
    close_fd(a_pipe_error[1]);
    int i_fd_output = a_pipe_output[0];
    int i_fd_error = a_pipe_error[0];
    ::fcntl(i_fd_output, F_SETFL, O_NONBLOCK);
    ::fcntl(i_fd_error, F_SETFL, O_NONBLOCK);

    const auto time_start = std::chrono::steady_clock::now();
    bool is_reaped = false;
    bool is_timed_out = false;
    int i_status = 0;

    while (true) {
        drain_fd(i_fd_output, result.s_standard_output);
        drain_fd(i_fd_error, result.s_standard_error);

        int i_wait_status = 0;
        const pid_t i_wait_result = ::waitpid(i_child, &i_wait_status, WNOHANG);
        if (i_child == i_wait_result) {
            is_reaped = true;
            i_status = i_wait_status;
        } else if (0 > i_wait_result && EINTR != errno) {
            result.error = current_error();
            close_fd(i_fd_output);
            close_fd(i_fd_error);
            return result;
        }

        if (is_reaped && 0 > i_fd_output && 0 > i_fd_error) {
            break;
        }

        int i_wait_ms = 50;
        if (0 < i_timeout_ms) {
            const auto i_elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                                       std::chrono::steady_clock::now() - time_start)
                                       .count();
            if (i_elapsed >= i_timeout_ms) {
                is_timed_out = true;
                ::kill(i_child, SIGKILL);
                if (!is_reaped) {
                    ::waitpid(i_child, &i_status, 0);
                }
                break;
            }
            const int i_remaining = i_timeout_ms - static_cast<int>(i_elapsed);
            if (i_remaining < i_wait_ms) {
                i_wait_ms = i_remaining;
            }
        }

        if (0 > i_fd_output && 0 > i_fd_error) {
            std::this_thread::sleep_for(std::chrono::milliseconds(i_wait_ms));
            continue;
        }
        struct pollfd a_poll[2];
        nfds_t u_count = 0;
        int i_index_output = -1;
        int i_index_error = -1;
        if (0 <= i_fd_output) {
            i_index_output = static_cast<int>(u_count);
            a_poll[u_count].fd = i_fd_output;
            a_poll[u_count].events = POLLIN;
            a_poll[u_count].revents = 0;
            ++u_count;
        }
        if (0 <= i_fd_error) {
            i_index_error = static_cast<int>(u_count);
            a_poll[u_count].fd = i_fd_error;
            a_poll[u_count].events = POLLIN;
            a_poll[u_count].revents = 0;
            ++u_count;
        }
        if (0 <= i_index_output) {
            a_poll[i_index_output].events |= POLLHUP;
        }
        if (0 <= i_index_error) {
            a_poll[i_index_error].events |= POLLHUP;
        }
        ::poll(a_poll, u_count, i_wait_ms);
    }

    close_fd(i_fd_output);
    close_fd(i_fd_error);

    if (is_timed_out) {
        result.is_timed_out = true;
        return result;
    }
    if (!is_reaped) {
        if (0 > ::waitpid(i_child, &i_status, 0)) {
            result.error = current_error();
            return result;
        }
    }
    if (WIFEXITED(i_status)) {
        result.i_exit_code = WEXITSTATUS(i_status);
    } else if (WIFSIGNALED(i_status)) {
        result.i_exit_code = 128 + WTERMSIG(i_status);
    } else {
        result.i_exit_code = 1;
    }
    result.is_ok = 0 == result.i_exit_code;
    return result;
}

} // namespace intent
