/*
 * Copyright (c) 2022-2026 Huawei Device Co., Ltd.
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
#include "event_server_test.h"

#include <fcntl.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include <cstring>
#include <vector>

#include "base/raw_data_base_def.h"
#include "event_server.h"
#include "platform_monitor.h"
#include "pipeline.h"
#include "file_util.h"
#include "securec.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

void EventServerTest::SetUp()
{
    platform.GetPluginMap();
}

void EventServerTest::TearDown()
{
}

/**
 * @tc.name: PlatformMonitorTest001
 * @tc.desc: Test public interfaces of PlatformMonitor
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, PlatformMonitorTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. collect cost time of a null event and a valid event.
     * @tc.steps: step2. trigger the break interface.
     * @tc.expected: all collection and break branches run without crash.
     */
    // covered chain functions: CollectCostTime, Breaking
    PlatformMonitor monitor;
    monitor.CollectCostTime(nullptr);

    auto event = std::make_shared<PipelineEvent>("EventServerTest", nullptr);
    monitor.CollectCostTime(event.get());

    monitor.Breaking();
    // SUCCEED if all monitor branches run without crash
    SUCCEED();
}
/**
 * @tc.name: SocketDeviceApiTest001
 * @tc.desc: Test Open/ReceiveMsg/IsValidMsg/GetEvents/Close of SocketDevice
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, SocketDeviceApiTest001, TestSize.Level3)
{
    auto dev = std::make_shared<SocketDevice>("hiview_covtest_socket", 5);
    ASSERT_EQ(dev->GetEvents(), 1u); // EPOLLIN
    // open + close lifecycle
    int ret = dev->Open();
    if (ret == 0) {
        std::vector<std::shared_ptr<EventReceiver>> receivers;
        dev->ReceiveMsg(receivers); // no message, covers read branch
        ASSERT_EQ(dev->Close(), 0);
    }
    // double close / un-opened close branch
    (void)dev->Close();
    // invalid message branches
    char msg[] = "hello";
    ASSERT_FALSE(dev->IsValidMsg(nullptr, 10));
    ASSERT_FALSE(dev->IsValidMsg(msg, 0));
    ASSERT_FALSE(dev->IsValidMsg(msg, -1));
    char rawBuf[64];
    int32_t rawLen = static_cast<int32_t>(sizeof(rawBuf));
    ASSERT_EQ(memcpy_s(rawBuf, sizeof(rawBuf), &rawLen, sizeof(rawLen)), EOK);
    ASSERT_EQ(memset_s(rawBuf + sizeof(rawLen), sizeof(rawBuf) - sizeof(rawLen), 'x',
        sizeof(rawBuf) - sizeof(rawLen)), EOK);
    ASSERT_FALSE(dev->IsValidMsg(rawBuf, sizeof(rawBuf) - 1)); // dataByteCnt(64) != len(63)
}

/**
 * @tc.name: PlatformMonitorApiTest001
 * @tc.desc: Test public stat/report interfaces of PlatformMonitor
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, PlatformMonitorApiTest001, TestSize.Level3)
{
    PlatformMonitor monitor;
    monitor.CollectCostTime(nullptr);
    monitor.Breaking();
    monitor.StartMonitor(std::make_shared<EventLoop>("pmTestLoop"));
    SUCCEED();
}

namespace {
const std::string COV_SOCKET_NAME = "hiview_cov_socket";
constexpr char COV_SOCKET_PATH[] = "/dev/unix/socket/hiview_cov_socket";
constexpr char COV_SOCKET_ENV[] = "OHOS_SOCKET_hiview_cov_socket";
constexpr char SYSEVENT_SOCKET_ENV[] = "OHOS_SOCKET_hisysevent";

class CovEventReceiver : public EventReceiver {
public:
    void HandlerEvent(std::shared_ptr<EventRaw::RawData> rawData) override
    {
        ++count_;
        if (rawData != nullptr) {
            lastLen_ = rawData->GetDataLength();
        }
    }
    int count_ = 0;
    uint32_t lastLen_ = 0;
};

bool FillSockAddr(struct sockaddr_un& addr)
{
    addr.sun_family = AF_UNIX;
    return memcpy_s(addr.sun_path, sizeof(addr.sun_path), COV_SOCKET_PATH, strlen(COV_SOCKET_PATH)) == EOK;
}

int BindCovSocket()
{
    FileUtil::ForceCreateDirectory("/dev/unix/socket");
    (void)unlink(COV_SOCKET_PATH);
    int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (fd < 0) {
        return -1;
    }
    struct sockaddr_un addr = {0};
    if (!FillSockAddr(addr)) {
        close(fd);
        return -1;
    }
    if (bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)) != 0) {
        close(fd);
        return -1;
    }
    int passCred = 1;
    (void)setsockopt(fd, SOL_SOCKET, SO_PASSCRED, &passCred, sizeof(passCred));
    (void)fcntl(fd, F_SETFL, O_NONBLOCK);
    setenv(COV_SOCKET_ENV, std::to_string(fd).c_str(), 1);
    return fd;
}

bool FillCovMsg(std::vector<char>& msg, uint32_t uid, uint32_t pid)
{
    const size_t uidOffset = sizeof(int32_t) + EventRaw::POS_OF_UID_IN_HEADER;
    const size_t pidOffset = sizeof(int32_t) + EventRaw::POS_OF_PID_IN_HEADER;
    if (msg.size() < pidOffset + sizeof(pid) || msg.size() < sizeof(int32_t)) {
        return false;
    }
    int32_t len = static_cast<int32_t>(msg.size());
    if (memcpy_s(msg.data(), msg.size(), &len, sizeof(len)) != EOK) {
        return false;
    }
    if (memcpy_s(msg.data() + uidOffset, msg.size() - uidOffset, &uid, sizeof(uid)) != EOK) {
        return false;
    }
    if (memcpy_s(msg.data() + pidOffset, msg.size() - pidOffset, &pid, sizeof(pid)) != EOK) {
        return false;
    }
    return true;
}

bool SendMsgToPath(const std::string& path, const std::vector<char>& msg)
{
    int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (fd < 0) {
        return false;
    }
    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    if (memcpy_s(addr.sun_path, sizeof(addr.sun_path), path.c_str(), path.size()) != EOK) {
        close(fd);
        return false;
    }
    ssize_t ret = sendto(fd, msg.data(), msg.size(), 0, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr));
    close(fd);
    return ret == static_cast<ssize_t>(msg.size());
}

bool SendCovMsg(const std::vector<char>& msg)
{
    return SendMsgToPath(COV_SOCKET_PATH, msg);
}
}

/**
 * @tc.name: SocketDeviceReceiveTest001
 * @tc.desc: Test SocketDevice Open/ReceiveMsg with a bound control socket
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, SocketDeviceReceiveTest001, TestSize.Level3)
{
    int fd = BindCovSocket();
    ASSERT_TRUE(fd >= 0);
    auto dev = std::make_shared<SocketDevice>(COV_SOCKET_NAME, 1);
    if (dev->Open() < 0) {
        close(fd);
        GTEST_SKIP() << "control socket is not available";
    }
    ASSERT_EQ(dev->GetName(), COV_SOCKET_NAME);
    ASSERT_EQ(dev->GetEvents(), 1u);

    auto receiver = std::make_shared<CovEventReceiver>();
    std::vector<std::shared_ptr<EventReceiver>> receivers = {receiver};
    // no pending message: the read failed branch is taken
    dev->ReceiveMsg(receivers);
    ASSERT_EQ(receiver->count_, 0);

    std::vector<char> msg(sizeof(int32_t) + sizeof(EventRaw::HiSysEventHeader) + 8, 0);
    ASSERT_TRUE(FillCovMsg(msg, static_cast<uint32_t>(getuid()), static_cast<uint32_t>(getpid())));
    ASSERT_TRUE(SendCovMsg(msg));
    dev->ReceiveMsg(receivers);
    ASSERT_EQ(receiver->count_, 1);
    ASSERT_EQ(receiver->lastLen_, static_cast<uint32_t>(msg.size() + 1));
    ASSERT_EQ(dev->Close(), 0);
}

/**
 * @tc.name: SocketDeviceInvalidMsgTest001
 * @tc.desc: Test SocketDevice ReceiveMsg with invalid message contents
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, SocketDeviceInvalidMsgTest001, TestSize.Level3)
{
    int fd = BindCovSocket();
    ASSERT_TRUE(fd >= 0);
    auto dev = std::make_shared<SocketDevice>(COV_SOCKET_NAME, 2);
    ASSERT_GE(dev->Open(), 0);
    auto receiver = std::make_shared<CovEventReceiver>();
    std::vector<std::shared_ptr<EventReceiver>> receivers = {receiver};

    const size_t msgLen = sizeof(int32_t) + sizeof(EventRaw::HiSysEventHeader);
    std::vector<char> bigMsg(msgLen, 0);
    int32_t hugeLen = 384 * 1024 + 1;
    ASSERT_EQ(memcpy_s(bigMsg.data(), bigMsg.size(), &hugeLen, sizeof(hugeLen)), EOK);
    ASSERT_TRUE(SendCovMsg(bigMsg));
    dev->ReceiveMsg(receivers);

    std::vector<char> badUidMsg(msgLen, 0);
    ASSERT_TRUE(FillCovMsg(badUidMsg, static_cast<uint32_t>(getuid()) + 1, static_cast<uint32_t>(getpid())));
    ASSERT_TRUE(SendCovMsg(badUidMsg));
    dev->ReceiveMsg(receivers);

    std::vector<char> badPidMsg(msgLen, 0);
    ASSERT_TRUE(FillCovMsg(badPidMsg, static_cast<uint32_t>(getuid()), static_cast<uint32_t>(getpid()) + 1));
    ASSERT_TRUE(SendCovMsg(badPidMsg));
    dev->ReceiveMsg(receivers);

    ASSERT_EQ(receiver->count_, 0);
    char shortMsg[8] = {0};
    ASSERT_FALSE(dev->IsValidMsg(shortMsg, 8));
    ASSERT_FALSE(dev->IsValidMsg(nullptr, -1));
    ASSERT_EQ(dev->Close(), 0);
}

/**
 * @tc.name: EventServerLifecycleTest001
 * @tc.desc: Test EventServer Start and Stop lifecycle without a control socket
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, EventServerLifecycleTest001, TestSize.Level3)
{
    (void)unsetenv(SYSEVENT_SOCKET_ENV);
    EventServer server;
    auto receiver = std::make_shared<CovEventReceiver>();
    server.AddReceiver(receiver);
    server.Start();
    server.Stop();
    SUCCEED();
}

/**
 * @tc.name: EventServerStartFlowTest001
 * @tc.desc: Test EventServer Start event loop with a bound hisysevent socket
 * @tc.type: FUNC
 */
HWTEST_F(EventServerTest, EventServerStartFlowTest001, TestSize.Level3)
{
    /**
     * @tc.steps: step1. bind a control socket for the hisysevent device.
     * @tc.steps: step2. start the server in a worker thread and stop it from the main thread.
     * @tc.steps: step3. wake the epoll loop with a valid message and join the thread.
     * @tc.expected: the server opens the device, monitors it and exits after stop.
     */
    // prepare a controllable socket whose path matches the device name prefix
    FileUtil::ForceCreateDirectory("/dev/unix/socket");
    constexpr char syseventSocketPath[] = "/dev/unix/socket/hisysevent_test";
    (void)unlink(syseventSocketPath);
    int fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    ASSERT_GE(fd, 0);
    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    ASSERT_EQ(memcpy_s(addr.sun_path, sizeof(addr.sun_path), syseventSocketPath,
        strlen(syseventSocketPath)), EOK);
    ASSERT_EQ(bind(fd, reinterpret_cast<struct sockaddr*>(&addr), sizeof(addr)), 0);
    int passCred = 1;
    (void)setsockopt(fd, SOL_SOCKET, SO_PASSCRED, &passCred, sizeof(passCred));
    (void)fcntl(fd, F_SETFL, O_NONBLOCK);
    setenv(SYSEVENT_SOCKET_ENV, std::to_string(fd).c_str(), 1);

    EventServer server;
    auto receiver = std::make_shared<CovEventReceiver>();
    server.AddReceiver(receiver);
    std::atomic<bool> started(false);
    std::thread serverThread([&server, &started]() {
        started.store(true);
        server.Start();
    });
    // wait until the server enters the event loop
    for (int i = 0; i < 100 && !started.load(); ++i) {
        usleep(50000); // 50ms per poll
    }
    usleep(200000); // 200ms: let the server enter epoll wait
    server.Stop();
    // wake the epoll wait with a valid message so the loop can observe the stop flag
    const size_t msgLen = sizeof(int32_t) + sizeof(EventRaw::HiSysEventHeader);
    std::vector<char> msg(msgLen, 0);
    ASSERT_TRUE(FillCovMsg(msg, static_cast<uint32_t>(getuid()), static_cast<uint32_t>(getpid())));
    ASSERT_TRUE(SendMsgToPath(syseventSocketPath, msg));
    serverThread.join();
    (void)unsetenv(SYSEVENT_SOCKET_ENV);
    close(fd);
    (void)unlink(syseventSocketPath);
}
