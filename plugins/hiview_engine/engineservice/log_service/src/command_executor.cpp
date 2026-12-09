/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: utility function
 * Author: zongquan
 * Create: 2022-06-09
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "command_executor.h"

#include <fcntl.h>
#include <sstream>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "file_util.h"
#include "hiview_logger.h"

extern char** environ;

namespace OHOS::HiviewDFX {
DEFINE_LOG_TAG("HIVIEW_COMMAND_EXECUTOR");
namespace {
constexpr int COMMAND_OPERATE_ERROR = -1;
constexpr int COMMAND_OPERATE_SUCCESS = 0;
constexpr int WAIT_CHILD_FINISH_SECOND = 3; // wait 3 seconds for child process exit
}

void CommandExecotor::DealWithArgument(
    const std::string& argument, std::string& buffer, std::vector<std::string>& args)
{
    if (argument.empty()) {
        HIVIEW_LOGE("argument is empty");
        return;
    }
    if (buffer.empty()) {
        if (argument[0] == '\'') {
            buffer.append(argument);
            buffer.erase(0, 1);
            if (argument[argument.size() - 1] == '\'') {
                buffer.erase(buffer.size() - 1);
                args.emplace_back(buffer);
                buffer.clear();
            }
            return;
        }
    }
    if (!buffer.empty()) {
        buffer.append(" ").append(argument);
        if (argument[argument.size() - 1] == '\'') {
            buffer.erase(buffer.size() - 1);
            args.emplace_back(buffer);
            buffer.clear();
        }
        return;
    }
    args.emplace_back(argument);
}

bool CommandExecotor::GetCommandDetail(const std::string& cmd, std::string& baseCmd, std::vector<std::string>& args)
{
    bool isGetBaseCommadn = false;
    std::string token;
    std::string subCmd;
    std::istringstream cmdStream(cmd);
    while (std::getline(cmdStream, token, ' ')) {
        if (!isGetBaseCommadn) {
            baseCmd = token;
            isGetBaseCommadn = true;
            continue;
        }
        DealWithArgument(token, subCmd, args);
    }

    if (baseCmd.empty()) {
        HIVIEW_LOGE("base command is empty");
        return false;
    }
    return true;
}

void CommandExecotor::ExecuteChildProcess(const std::string& cmd, const std::vector<std::string>& args)
{
    HIVIEW_LOGD("child process, cmd: %{public}s", cmd.c_str());
    std::vector<char *> argv;
    argv.push_back(const_cast<char *>(cmd.c_str()));
    for (const auto& arg : args) {
        argv.push_back(const_cast<char *>(arg.c_str()));
    }
    argv.push_back(nullptr); // run exec command need argv to end with nullptr.
    // pass the caller environment so that the command can be found through PATH
    if (execvpe(argv[0], &argv[0], environ) < 0) {
        HIVIEW_LOGE("run command %{public}s execvp error.", cmd.c_str());
        // 将失败原因写入子进程已被重定向的 stderr(即调用方指定的输出文件),
        // 便于板上定位 exec 失败(如 PATH/文件不存在/权限)
        dprintf(STDERR_FILENO, "EXEC_FAIL cmd=%s errno=%d\n", cmd.c_str(), errno);
    }
    _exit(-1); // execvp failed.
}

void CommandExecotor::NotifyAndWaitChildProcessExit(int childPid, int waitTimeSecond)
{
    kill(childPid, SIGUSR1); // notify child process to exit
    int waitTime = 0;
    int status = 0;
    do {
        waitpid(childPid, &status, WNOHANG);
        if (WIFEXITED(status)) {
            HIVIEW_LOGI("notify child exit: %{public}d", waitTime);
            return;
        }
        sleep(1); // sleep 1 seconds, wait for child process to exit
        ++waitTime;
    } while (waitTime < waitTimeSecond);
    kill(childPid, SIGKILL); // kill child process after wait time out
    HIVIEW_LOGI("kill child after notify time out.");
}

void CommandExecotor::TimedWaitChildProcess(int childPid, int limitTime)
{
    sigset_t mask;
    sigset_t orig_mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGCHLD);
    if (sigprocmask(SIG_BLOCK, &mask, &orig_mask) < 0) {
        HIVIEW_LOGE("sigprocmask error");
        return;
    }

    struct timespec timeout;
    timeout.tv_sec = limitTime / 1000; // 1000 means convert to seconds
    timeout.tv_nsec = 0;
    do {
        if (sigtimedwait(&mask, NULL, &timeout) < 0) {
            if (errno == EINTR) {
                /* Interrupted by a signal other than SIGCHLD. */
                continue;
            } else {
                HIVIEW_LOGI("sigtimedwait error: %{public}d", errno);
                // Timeout, killing child
                NotifyAndWaitChildProcessExit(childPid, WAIT_CHILD_FINISH_SECOND);
            }
        } else {
            HIVIEW_LOGD("got child quit signal");
        }
        break;
    } while (true);
}

int CommandExecotor::ExecCmd(const std::string& cmd, const std::vector<std::string>& args,
    const std::string& path, int limitTime)
{
    HIVIEW_LOGD("run command: %{public}s, limitTime: %{public}d", cmd.c_str(), limitTime);
    int fd = open((path.empty() ? "/dev/null" : path.c_str()), O_RDWR | O_CREAT, FileUtil::FILE_PERM_660);
    if (fd < 0 && !path.empty()) {
        HIVIEW_LOGE("open file %{public}s fail.", path.c_str());
        return COMMAND_OPERATE_ERROR;
    }
    pid_t pid = fork();
    if (pid < 0) {
        if (fd >= 0) {
            close(fd);
        }
        HIVIEW_LOGE("run command fork error.");
        return COMMAND_OPERATE_ERROR;
    } else if (pid == 0) {
        // redirect stdio in the child process only, so that the caller keeps its own stdio
        if (fd >= 0) {
            dup2(fd, STDIN_FILENO);
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);
            if (fd > STDERR_FILENO) {
                close(fd);
            }
        }
        ExecuteChildProcess(cmd, args);
    } else {
        int ret = COMMAND_OPERATE_SUCCESS;
        if (limitTime > 0) {
            TimedWaitChildProcess(pid, limitTime);
        }
        if (waitpid(pid, nullptr, 0) != pid) {
            HIVIEW_LOGE("run command error.");
            ret = COMMAND_OPERATE_ERROR;
        } else {
            HIVIEW_LOGI("run command successfully");
        }
        if (fd >= 0) {
            close(fd);
        }
        return ret;
    }
    return COMMAND_OPERATE_SUCCESS;
}

int CommandExecotor::RunCmdToFile(const std::string& cmd, const std::string& path, const uint64_t& limitTime)
{
    std::string baseCmd;
    std::vector<std::string> args;
    if (!GetCommandDetail(cmd, baseCmd, args)) {
        return COMMAND_OPERATE_ERROR;
    }
    return ExecCmd(baseCmd, args, path, limitTime);
}
}
