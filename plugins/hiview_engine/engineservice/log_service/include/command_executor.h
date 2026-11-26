/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
 * Description: command executor interface definition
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

#ifndef HIVIEW_ENGINE_COMMAND_EXECUTOR_H
#define HIVIEW_ENGINE_COMMAND_EXECUTOR_H

#include <string>
#include <vector>

namespace OHOS::HiviewDFX {
class CommandExecotor {
public:
    static int RunCmdToFile(const std::string& cmd, const std::string& path, const uint64_t& limitTime);
    static int ExecCmd(const std::string& cmd, const std::vector<std::string>& args,
        const std::string& path, int limitTime);
private:
    CommandExecotor() {}
    ~CommandExecotor() {}

    static void DealWithArgument(const std::string& argument, std::string& buffer, std::vector<std::string>& args);
    static bool GetCommandDetail(const std::string& cmd, std::string& baseCmd, std::vector<std::string>& args);
    static void ExecuteChildProcess(const std::string& cmd, const std::vector<std::string>& args);
    static void TimedWaitChildProcess(int childPid, int limitTime);
    static void NotifyAndWaitChildProcessExit(int childPid, int waitTimeSecond);
};
}
#endif
