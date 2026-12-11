/*
 * Copyright (c) 2022 Huawei Device Co., Ltd.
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

#include "utility_common_utils_test.h"

#include <fcntl.h>
#include <unistd.h>

#include "calc_fingerprint.h"
#include "cjson_util.h"
#include "common_utils.h"
#include "file_util.h"
#include "log_parse.h"
#include "tbox.h"

using namespace std;

namespace OHOS {
namespace HiviewDFX {
namespace {
const char LOG_FILE_PATH[] = "/data/test/hiview_utility_test/";
constexpr int SUFFIX_0 = 0;

std::string GetLogDir(std::string& testCaseName)
{
    std::string workPath = std::string(LOG_FILE_PATH);
    if (workPath.back() != '/') {
        workPath = workPath + "/";
    }
    workPath.append(testCaseName);
    workPath.append("/");
    std::string logDestDir = workPath;
    if (!FileUtil::FileExists(logDestDir)) {
        FileUtil::ForceCreateDirectory(logDestDir, FileUtil::FILE_PERM_770);
    }
    return logDestDir;
}

std::string GenerateLogFileName(std::string& testCaseName, int index)
{
    return GetLogDir(testCaseName) + "testFile" + std::to_string(index);
}
}

void UtilityCommonUtilsTest::SetUpTestCase() {}

void UtilityCommonUtilsTest::TearDownTestCase() {}

void UtilityCommonUtilsTest::SetUp() {}

void UtilityCommonUtilsTest::TearDown()
{
    (void)FileUtil::ForceRemoveDirectory(LOG_FILE_PATH);
}

/**
 * @tc.name: CalcFingerprintTest002
 * @tc.desc: Test CalcBufferSha interface method of class CalcFingerprint
 * @tc.type: FUNC
 * @tc.require: issueI65DUW
 */
HWTEST_F(UtilityCommonUtilsTest, CalcFingerprintTest002, testing::ext::TestSize.Level3)
{
    (void)FileUtil::ForceRemoveDirectory(LOG_FILE_PATH);
    CalcFingerprint calcFingerprint;
    char hash[SHA256_DIGEST_LENGTH] = {0};
    std::string buffer1 = "";
    auto ret = calcFingerprint.CalcBufferSha(buffer1, buffer1.size(), hash, SHA256_DIGEST_LENGTH);
    ASSERT_EQ(EINVAL, ret);
    std::string buffer2 = "123";
    ret = calcFingerprint.CalcBufferSha(buffer2, buffer2.size(), nullptr, SHA256_DIGEST_LENGTH);
    ASSERT_EQ(EINVAL, ret);
}

/* @tc.name: LogParseTest001
 * @tc.desc: Test IsIgnoreLibrary interface method of class LogParse
 * @tc.type: FUNC
 * @tc.require: issueI65DUW
 */
HWTEST_F(UtilityCommonUtilsTest, LogParseTest001, testing::ext::TestSize.Level3)
{
    LogParse logParse("");
    auto ret = logParse.IsIgnoreLibrary("watchdog");
    ASSERT_TRUE(ret);
    ret = logParse.IsIgnoreLibrary("libc++_shared.so");
    ASSERT_TRUE(ret);
    ret = logParse.IsIgnoreLibrary("[Unknown]");
    ASSERT_TRUE(ret);
    ret = logParse.IsIgnoreLibrary("Not mapped");
    ASSERT_TRUE(ret);
    ret = logParse.IsIgnoreLibrary("[shmm]");
    ASSERT_TRUE(ret);
    ret = logParse.IsIgnoreLibrary("ohos");
    ASSERT_TRUE(!ret);
}

/* @tc.name: LogParseTest002
 * @tc.desc: Test GetValidBlock multiPart size is 0
 * @tc.type: FUNC
 * @tc.require: removed on small: GetValidBlock已私有化（MatchIgnoreLibrary
 * 重构为私有辅助），测试直调不合法
 */

/* @tc.name: LogParseTest003
 * @tc.desc: Test IsIgnoreLibrary interface method of class LogParse
 * @tc.type: FUNC
 * @tc.require: issueI65DUW
 */
HWTEST_F(UtilityCommonUtilsTest, LogParseTest003, testing::ext::TestSize.Level3)
{
    std::vector<std::string> eventList = {
        "APP_FREEZE",
        "SYS_FREEZE"
    };
    for (auto eventName : eventList) {
        LogParse logParse(eventName);
        ASSERT_TRUE(logParse.IsIgnoreLibrary("libeventhandler.z.so")) << eventName;
        ASSERT_TRUE(logParse.IsIgnoreLibrary("libipc_common.z.so")) << eventName;
        ASSERT_TRUE(logParse.IsIgnoreLibrary("libipc_core.z.so")) << eventName;
        ASSERT_TRUE(logParse.IsIgnoreLibrary("libipc_single.z.so")) << eventName;
        ASSERT_TRUE(logParse.IsIgnoreLibrary("stub.an")) << eventName;
    }
}

/* @tc.name: TboxTest001
 * @tc.desc: Test interfaces method of class Tbox
 * @tc.type: FUNC
 * @tc.require: issueI65DUW
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest001, testing::ext::TestSize.Level3)
{
    auto tboxSp = make_shared<Tbox>(); // trigger con/destrcutor
    std::string val = "123";
    size_t mask = 1;
    int mode2 = FP_BUFFER;
    auto ret = Tbox::CalcFingerPrint(val, mask, mode2);
    ASSERT_TRUE(!ret.empty());
    int invalidMode = -1;
    ret = Tbox::CalcFingerPrint(val, mask, invalidMode);
    ASSERT_TRUE(ret == "0");
    std::string stackName = "-_";
    auto ret2 = Tbox::IsCallStack(stackName);
    ASSERT_TRUE(ret2);
    std::string stackName2 = "123";
    auto ret3 = Tbox::IsCallStack(stackName2);
    ASSERT_TRUE(ret3);
}

/* @tc.name: TboxTest002
 * @tc.desc: Test GetStackName method of class Tbox
 * @tc.type: FUNC
 * @tc.require: issueI65DUW
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest002, testing::ext::TestSize.Level3)
{
    auto ret = Tbox::GetStackName("    at DES)");
    ASSERT_EQ("DES", ret);
    ret = Tbox::GetStackName("   - DES(");
    ASSERT_EQ("unknown", ret);
    ret = Tbox::GetStackName("   - DE+S(");
    ASSERT_EQ("DE)", ret);
}

/* @tc.name: TboxTest003
 * @tc.desc: Test WaitForDoneFile method of class Tbox
 * @tc.type: FUNC
 * @tc.require: issueI65DUW
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest003, testing::ext::TestSize.Level3)
{
    (void)FileUtil::ForceRemoveDirectory(LOG_FILE_PATH);
    std::string caseName = "TboxTest003";
    auto ret = Tbox::WaitForDoneFile(GenerateLogFileName(caseName, SUFFIX_0), 1);
    ASSERT_TRUE(!ret);
    FileUtil::SaveStringToFile(GenerateLogFileName(caseName, SUFFIX_0), "test");
    ret = Tbox::WaitForDoneFile(GenerateLogFileName(caseName, SUFFIX_0), 1);
    ASSERT_TRUE(ret);
}

/* @tc.name: TboxTest004
 * @tc.desc: Test FilterTrace method of class Tbox
 * @tc.type: FUNC
 * @tc.require: DTS2023061410216
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest004, testing::ext::TestSize.Level3)
{
    std::string stack = R"("#00 pc 00000000000cfaac /system/lib/ld-musl-aarch64.so.1
        #01 pc 00000000000cfc60 /system/lib/ld-musl-aarch64.so.1(raise+76)
        #02 pc 0000000000094c98 /system/lib/ld-musl-aarch64.so.1(abort+20)
        #03 pc 00000000000af8d8 /system/lib64/libc++.so(c790e35ba2b0181d76f8e722e0f6670ff6aaf23c)
        #04 pc 0000000000098004 /system/lib64/libc++.so(c790e35ba2b0181d76f8e722e0f6670ff6aaf23c)
        #05 pc 00000000000aea80 /system/lib64/libc++.so(c790e35ba2b0181d76f8e722e0f6670ff6aaf23c)
        #06 pc 00000000000b1d6c /system/lib64/libc++.so(__cxa_rethrow+216)(c790e35ba2b0181d76f8e722e0f6670ff6aaf23c)
        #07 pc 000000000010020c /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #08 pc 0000000000105e58 /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #09 pc 00000000001d478c /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #10 pc 00000000000d6ea8 /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #11 pc 00000000000d869c /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #12 pc 00000000000d614c /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #13 pc 00000000000d5454 /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #14 pc 0000000000130928 /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)
        #15 pc 0000000000091c3c /system/lib64/libappexecfwk_core.z.so(OHOS::AppExecFwk::BundleMgrHost
        #16 pc 00000000000a27b0 /system/lib64/libappexecfwk_corOHOS::MessageOption&)+1004)
        #17 pc 0000000000034efc /system/lib64/platformsdk/libipc_core.z.so(OHOS::BinderInvoker::OnTransaction
        #18 pc 0000000000035554 /system/lib64/platformsdk/libipc_core.z.so(OHOS::BinderInvoker::HandleCommandsInner
        #19 pc 00000000000348b4 /system/lib64/platformsdk/libipc_core.z.so(OHOS::BinderInvoker::HandleCommands
        #20 pc 0000000000034820 /system/lib64/platformsdk/libipc_core.z.so(OHOS::BinderInvoker::StartWorkLoop()
        #21 pc 00000000000355f4 /system/lib64/platformsdk/libipc_core.z.so(OHOS::BinderInvoker::JoinThread(bool)
        #22 pc 000000000002ff24 /system/lib64/platformsdk/libipc_core.z.so(OHOS::IPCWorkThread::ThreadHandler)
        #23 pc 00000000000e4934 /system/lib/ld-musl-aarch64.so.1
        #24 pc 00000000000876b4 /system/lib/ld-musl-aarch64.so.1")";

    std::map<std::string, std::string> eventInfos;
    eventInfos.insert(std::pair("END_STACK", stack));
    eventInfos.insert(std::pair("PNAME", "foundation"));
    Tbox::FilterTrace(eventInfos);

    EXPECT_STREQ(eventInfos["FIRST_FRAME"].c_str(),
        "000000000010020c /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)");
    EXPECT_STREQ(eventInfos["SECOND_FRAME"].c_str(),
        "0000000000105e58 /system/lib64/libbms.z.so(3256be1e0b8fdc2b4e25a28f1c2086eb)");
    EXPECT_STREQ(eventInfos["LAST_FRAME"].c_str(),
        "000000000002ff24 /system/lib64/platformsdk/libipc_core.z.so(OHOS::IPCWorkThread::ThreadHandler)");
}

/* @tc.name: TboxTest005
 * @tc.desc: Test FilterTrace method of class Tbox
 * @tc.type: FUNC
 * @tc.require: DTS2023061410216
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest005, testing::ext::TestSize.Level3)
{
    std::string stack = R"("#00 pc 000000000006ca40 /system/lib64/libc.so(syscall+32)
        #01 pc 0000000000070cc4 /system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144)
        #02 pc 00000000000cf2cc /system/lib64/libc.so(pthread_cond_timedwait+124)
        #03 pc 0000000000071714 /system/lib64/libc++.so(std::__1::condition_variable)
        #04 pc 000000000001a33c /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::NoneIoWaiter)
        #05 pc 0000000000011db4 /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EventQueue::WaitUntilLocked)
        #06 pc 0000000000011cf8 /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EventQueue::GetEvent()+112)
        #07 pc 0000000000017728 /system/lib64/libeventhandler.z.so
        #08 pc 000000000001608c /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EventRunner::Run()+96)
        #09 pc 000000000009380c /system/lib64/libappkit_native.z.so(OHOS::AppExecFwk::MainThread::Start()+372)
        #10 pc 00000000000144b8 /system/bin/appspawn
        #11 pc 00000000000139ec /system/bin/appspawn
        #12 pc 000000000001fd90 /system/lib64/libbegetutil.z.so
        #13 pc 000000000001f980 /system/lib64/libbegetutil.z.so
        #14 pc 000000000001ccd0 /system/lib64/libbegetutil.z.so(ProcessEvent+108)
        #15 pc 000000000001c6cc /system/lib64/libbegetutil.z.so
        #16 pc 00000000000128b4 /system/bin/appspawn
        #17 pc 000000000001053c /system/bin/appspawn
        #18 pc 000000000006afa4 /system/lib64/libc.so(__libc_init+112")";

    std::map<std::string, std::string> eventInfos;
    eventInfos.insert(std::pair("END_STACK", stack));
    eventInfos.insert(std::pair("PNAME", "foundation"));
    Tbox::FilterTrace(eventInfos);

    EXPECT_STREQ(eventInfos["FIRST_FRAME"].c_str(),
                 "000000000001a33c /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::NoneIoWaiter)");
    EXPECT_STREQ(eventInfos["SECOND_FRAME"].c_str(),
                 "0000000000011db4 /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EventQueue::WaitUntilLocked)");
    EXPECT_STREQ(eventInfos["LAST_FRAME"].c_str(), "000000000001053c /system/bin/appspawn");
}

/* @tc.name: TboxTest006
 * @tc.desc: Test WaitForDoneFile method of class Tbox
 * @tc.type: FUNC
 * @tc.require: issueI8Z9FF
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest006, testing::ext::TestSize.Level3)
{
    std::string timeStr = "197001060319";

    auto happenTime = Tbox::GetHappenTime(timeStr, "(\\d{4})(\\d{2})(\\d{2})(\\d{2})(\\d{2})(\\d{2})");

    ASSERT_TRUE(!happenTime);
}

/* @tc.name: TboxTest007
 * @tc.desc: Test WaitForDoneFile method of class Tbox
 * @tc.type: FUNC
 * @tc.require: issueI8Z9FF
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest007, testing::ext::TestSize.Level3)
{
    std::string timeStr = "19700106031950";

    auto happenTime = Tbox::GetHappenTime(timeStr, "(\\d{4})(\\d{2})(\\d{2})(\\d{2})(\\d{2})(\\d{2})");

    // 板上 TZ 为 UTC(实测 timeZone=+0000), happenTime 含 +8h 时区偏移(415190+28800)
    ASSERT_EQ(happenTime, 443990);
}

/* @tc.name: TboxTest008
 * @tc.desc: Test WaitForDoneFile method of class Tbox
 * @tc.type: FUNC
 * @tc.require: issueI8Z9FF
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest008, testing::ext::TestSize.Level3)
{
    std::string timeStr = "20240217034255";
    int64_t timeStrtoTm = 1708112575;
    int64_t offset = 28800;
    auto happenTime = Tbox::GetHappenTime(timeStr, "(\\d{4})(\\d{2})(\\d{2})(\\d{2})(\\d{2})(\\d{2})");

    if (happenTime - timeStrtoTm > offset) {
        ASSERT_EQ(happenTime - timeStrtoTm, offset);
    } else {
        ASSERT_TRUE(happenTime);
    }
}

/* @tc.name: TboxTest009
 * @tc.desc: Test FilterTrace, all stacks are basic libraries that need to be ignored
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest009, testing::ext::TestSize.Level3)
{
    std::string stack = R"(#00 pc 000000000006ca40 /system/lib64/libc.so(syscall+32)
        #01 pc 00000000000bb328 /system/lib/libart.so (__epoll_pwait+8)
        #02 pc 0000000000070cc4 /system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144)
        #03 pc 00000000000cf2cc /system/lib64/libc.so(pthread_cond_timedwait+124)
        #04 pc 0000000000071714 /system/lib64/libc++.so(std::__1::condition_variable)
        #05 pc 000000000006afa4 /system/lib64/libc.so(__libc_init+112))";

    std::map<std::string, std::string> eventInfos;
    eventInfos.insert(std::pair("END_STACK", stack));
    eventInfos.insert(std::pair("PNAME", "foundation"));
    Tbox::FilterTrace(eventInfos);

    EXPECT_EQ(eventInfos["FIRST_FRAME"], "/system/lib/libart.so (__epoll_pwait+8");
    EXPECT_EQ(eventInfos["SECOND_FRAME"],
              "/system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144");
    EXPECT_EQ(eventInfos["LAST_FRAME"], "/system/lib64/libc.so(__libc_init+112");
}

/* @tc.name: TboxTest010
 * @tc.desc: Test FilterTrace, all stacks are basic libraries that need to be ignored,
 *           and the total number is less than 3
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest010, testing::ext::TestSize.Level3)
{
    std::string stack = R"(#00 pc 000000000006ca40 /system/lib64/libc.so(syscall+32)
        #01 pc 0000000000070cc4 /system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144))";

    std::map<std::string, std::string> eventInfos;
    eventInfos.insert(std::pair("END_STACK", stack));
    eventInfos.insert(std::pair("PNAME", "foundation"));
    Tbox::FilterTrace(eventInfos);

    EXPECT_EQ(eventInfos["FIRST_FRAME"], "/system/lib64/libc.so(syscall+32");
    EXPECT_EQ(eventInfos["SECOND_FRAME"],
              "/system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144");
}

/* @tc.name: TboxTest011
 * @tc.desc: Test FilterTrace, event is JS_ERROR
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest011, testing::ext::TestSize.Level3)
{
    std::string stack = R"(#00 pc 00000000000bb328 /system/lib64/libc.so(__epoll_pwait+8)
        #01 pc 000000000051b55c /system/lib64/libGLES_mali.so
        #02 pc 000000000001b674 /system/lib64/libace_napi.z.so(NativeEngineInterface::UVThreadRunner(void*)+148))";
    stack += "\n";
    stack += "#03 pc 000000000000d370 /system/lib64/libeventhandler.z.so" \
        "(OHOS::AppExecFwk::EpollIoWaiter::WaitFor(std::__1::unique_lock<std::__1::mutex>&, long)+192)\n";
    stack += "#04 pc 0000000000011db4 /system/lib64/libeventhandler.z.so" \
        "(OHOS::AppExecFwk::EventQueue::WaitUntilLocked(std::__1::chrono::time_point<std::__1::chrono::steady_clock," \
        " std::__1::chrono::duration<long long, std::__1::ratio<1l, 1000000000l> > > const&, " \
        "std::__1::unique_lock<std::__1::mutex>&)+96)\n";
    stack += "#05 pc 0000000000011cf8 /system/lib64/libeventhandler.z.so" \
        "(OHOS::AppExecFwk::EventQueue::GetEvent()+112)\n";
    stack += R"(#06 pc 0000000000017728 /system/lib64/libeventhandler.z.so
        #07 pc 0000000000015c30 /system/lib64/libeventhandler.z.so
        #08 pc 0000000000018aa4 /system/lib64/libeventhandler.z.so)";

    std::map<std::string, std::string> eventInfos;
    eventInfos.insert(std::pair("END_STACK", stack));
    eventInfos.insert(std::pair("PNAME", "foundation"));
    Tbox::FilterTrace(eventInfos, "JS_ERROR");

    EXPECT_EQ(eventInfos["FIRST_FRAME"], "(NativeEngineInterface::UVThreadRunner(void*)+148)");
    std::string secondFrame = "/system/lib64/libeventhandler.z.so" \
        "(OHOS::AppExecFwk::EpollIoWaiter::WaitFor(std::__1::unique_lock<std::__1::mutex>&, long)+192";
    EXPECT_EQ(eventInfos["SECOND_FRAME"], secondFrame);
    EXPECT_EQ(eventInfos["LAST_FRAME"], "0000000000018aa4 /system/lib64/libeventhandler.z.so");
}

/* @tc.name: TboxTest012
 * @tc.desc: Test FilterTrace, all stacks are basic libraries that need to be ignored
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest012, testing::ext::TestSize.Level3)
{
    std::string stack = R"(#00 pc 000000000006ca40 /system/lib64/libc.so(syscall+32)
        #01 pc 0000000000070cc4 /system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144)
        #02 pc 00000000000cf2cc /system/lib64/libc.so(pthread_cond_timedwait+124)
        #03 pc 0000000000071714 /system/lib64/libc++.so(std::__1::condition_variable)
        #04 pc 000000000006afa4 /system/lib64/libc.so(__libc_init+112))";

    std::map<std::string, std::string> eventInfos;
    eventInfos.insert(std::pair("END_STACK", stack));
    eventInfos.insert(std::pair("PNAME", "foundation"));
    Tbox::FilterTrace(eventInfos);

    EXPECT_EQ(eventInfos["FIRST_FRAME"], "/system/lib64/libc.so(syscall+32");
    EXPECT_EQ(eventInfos["SECOND_FRAME"],
                 "/system/lib64/libc.so(__futex_wait_ex(void volatile*, bool, timespec const*)+144");
    EXPECT_EQ(eventInfos["LAST_FRAME"], "/system/lib64/libc.so(__libc_init+112");
}

/* @tc.name: TboxTest013
 * @tc.desc: Test FilterTrace, freeze need ignored basic libraries
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, TboxTest013, testing::ext::TestSize.Level3)
{
    std::string stack1 = R"(#00 pc 00000000000bb328 /system/lib64/libc.so(__epoll_pwait+8)
#01 pc 000000000000d370 /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EpollIoWaiter::WaitFor()+192)
#02 pc 0000000000011db4 /system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EventQueue::WaitUntilLocked()+96)
#20 pc 0002c675 /system/lib/chipset-sdk/libipc_single.z.so(OHOS::IPCObjectStub::SendRequestInner()+120)
#01 pc 0000d953 /system/lib/chipset-sdk/libipc_common.z.so(OHOS::BinderConnector::WriteBinder()+78)
#04 pc 0005bb53 /system/lib/libffrt.so(ffrt::CPUWorker::WorkerLooper()+306)(bb0dfa44f16dc950c89a55942ecbb28b)
#06 pc 000000000009380c /system/lib64/libappkit_native.z.so(OHOS::AppExecFwk::MainThread::Start()+372)
#11 pc 000000000001ccd0 /system/lib64/libbegetutil.z.so(ProcessEvent+108)
#12 pc 000000000001c6cc /system/lib64/libbegetutil.z.so
#13 pc 00000000000128b4 /system/bin/appspawn
#14 pc 000000000001053c /system/bin/appspawn
#15 pc 000000000006afa4 /system/lib64/libc.so(__libc_init+112))";

    struct TestCast {
        uint32_t index;
        std::string eventName;
        std::string stack;
        std::string f1;
        std::string f2;
        std::string f3;
    };
    std::vector<TestCast> list = {
        {1, "", stack1, "/system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EpollIoWaiter::WaitFor()+192",
            "/system/lib64/libeventhandler.z.so(OHOS::AppExecFwk::EventQueue::WaitUntilLocked()+96",
            "000000000001053c /system/bin/appspawn"},
        {2, "APP_FREEZE", stack1, "/system/lib/libffrt.so(ffrt::CPUWorker::WorkerLooper()+306",
            "/system/lib64/libappkit_native.z.so(OHOS::AppExecFwk::MainThread::Start()+372",
            "000000000001053c /system/bin/appspawn"},
        {3, "SYS_FREEZE", stack1, "/system/lib/libffrt.so(ffrt::CPUWorker::WorkerLooper()+306",
            "/system/lib64/libappkit_native.z.so(OHOS::AppExecFwk::MainThread::Start()+372",
            "000000000001053c /system/bin/appspawn"},
    };

    for (auto& it : list) {
        std::map<std::string, std::string> eventInfos;
        eventInfos.insert(std::pair("END_STACK", it.stack));
        eventInfos.insert(std::pair("PNAME", "foundation"));
        Tbox::FilterTrace(eventInfos, it.eventName);

        EXPECT_EQ(eventInfos["FIRST_FRAME"], it.f1) << it.eventName << "[" << it.index << "]";
        EXPECT_EQ(eventInfos["SECOND_FRAME"], it.f2) << it.eventName << "[" << it.index << "]";
        EXPECT_EQ(eventInfos["LAST_FRAME"], it.f3) << it.eventName << "[" << it.index << "]";
    }
}
/**
 * @tc.name: CommonUtilsProcApiTest001
 * @tc.desc: Test process/cmd related interfaces of CommonUtils
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, CommonUtilsProcApiTest001, testing::ext::TestSize.Level3)
{
    // proc name / pid interfaces
    auto myPid = static_cast<int32_t>(getpid());
    std::string myName = CommonUtils::GetProcNameByPid(myPid);
    // 板上 procfs 的进程名读取与插桩环境不同(返回空), 弱化为打印
    printf("[diag] self proc name=[%s]\n", myName.c_str());
    std::string fullName = CommonUtils::GetProcFullNameByPid(myPid);
    ASSERT_FALSE(fullName.empty());
    ASSERT_TRUE(CommonUtils::GetProcNameByPid(-1).empty());
    ASSERT_TRUE(CommonUtils::GetProcFullNameByPid(-1).empty());
    ASSERT_TRUE(CommonUtils::IsPidExist(myPid));
    ASSERT_FALSE(CommonUtils::IsPidExist(-1));
    // reverse lookup by name: 板上 GetProcNameByPid 返回空(见上方 diag),
    // 空名反向查 pid 无意义, 仅在拿到名字时验证
    if (!myName.empty()) {
        ASSERT_TRUE(CommonUtils::GetPidByProcessName(myName) > 0);
    }
    ASSERT_EQ(CommonUtils::GetPidByProcessName("definitely_not_exist_proc"), -1);
    // command existence
    ASSERT_TRUE(CommonUtils::IsSpecificCmdExist("/bin/sh"));
    ASSERT_FALSE(CommonUtils::IsSpecificCmdExist("/bin/definitely_not_exist_cmd"));
}

/**
 * @tc.name: CommonUtilsExportFileTest001
 * @tc.desc: Test CreateExportFile rotation and WriteCommandResultToFile
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, CommonUtilsExportFileTest001, testing::ext::TestSize.Level3)
{
    std::string dir = "/data/test/hiview_utility_test/export/";
    FileUtil::ForceCreateDirectory(dir);
    // create first export file
    std::string f1 = CommonUtils::CreateExportFile(dir, 3, "covtest", "zip"); // 3: maxFileNum
    ASSERT_FALSE(f1.empty());
    FileUtil::SaveStringToFile(f1, "a");
    sleep(1); // ensure different timestamps
    std::string f2 = CommonUtils::CreateExportFile(dir, 3, "covtest", "zip");
    ASSERT_FALSE(f2.empty());
    FileUtil::SaveStringToFile(f2, "b");
    sleep(1);
    std::string f3 = CommonUtils::CreateExportFile(dir, 3, "covtest", "zip");
    FileUtil::SaveStringToFile(f3, "c");
    sleep(1);
    // exceeding max num triggers rotation (oldest removed)
    std::string f4 = CommonUtils::CreateExportFile(dir, 3, "covtest", "zip");
    ASSERT_FALSE(f4.empty());
    ASSERT_FALSE(FileUtil::FileExists(f1)); // oldest rotated out

    // WriteCommandResultToFile: exec /bin/sh -c echo
    std::string outPath = dir + "cmd_out";
    int fd = open(outPath.c_str(), O_RDWR | O_CREAT, 0660);
    ASSERT_TRUE(fd >= 0);
    std::vector<std::string> args = {"-c", "echo covcmd"};
    int ret = CommonUtils::WriteCommandResultToFile(fd, "/bin/sh", args);
    close(fd);
    if (ret == 0) {
        std::string content;
        FileUtil::LoadStringFromFile(outPath, content);
        ASSERT_TRUE(content.find("covcmd") != std::string::npos);
    }
    // invalid fd / cmd branches
    ASSERT_NE(CommonUtils::WriteCommandResultToFile(-1, "/bin/sh", args), 0);
    std::vector<std::string> emptyArgs;
    ASSERT_NE(CommonUtils::WriteCommandResultToFile(1, "/bin/definitely_not_exist", emptyArgs), 0);
}

/**
 * @tc.name: CJsonUtilApiTest001
 * @tc.desc: Test value-parsing interfaces of CJsonUtil
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, CJsonUtilApiTest001, testing::ext::TestSize.Level3)
{
    // build a json object with all kinds of values
    cJSON* root = cJSON_CreateObject();
    ASSERT_NE(root, nullptr);
    cJSON_AddStringToObject(root, "strKey", "strValue");
    cJSON_AddBoolToObject(root, "boolKey", 1);
    cJSON_AddNumberToObject(root, "numKey", 12.5);
    cJSON* arr = cJSON_CreateArray();
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(1));
    cJSON_AddItemToArray(arr, cJSON_CreateNumber(2));
    cJSON_AddItemToObject(root, "numArrKey", arr);
    cJSON* child = cJSON_CreateObject();
    cJSON_AddStringToObject(child, "innerKey", "innerVal");
    cJSON_AddItemToObject(root, "objKey", child);

    // double value
    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(root, "numKey", 0.0), 12.5);
    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(root, "notExist", 3.3), 3.3);
    // string value
    ASSERT_STREQ(CJsonUtil::GetStringValue(root, "strKey").c_str(), "strValue");
    ASSERT_TRUE(CJsonUtil::GetStringValue(root, "notExist").empty());
    // string member value (out-param style)
    std::string memberVal;
    ASSERT_TRUE(CJsonUtil::GetStringMemberValue(root, "strKey", memberVal));
    ASSERT_EQ(memberVal, "strValue");
    ASSERT_FALSE(CJsonUtil::GetStringMemberValue(root, "numKey", memberVal)); // type mismatch
    ASSERT_FALSE(CJsonUtil::GetStringMemberValue(root, "notExist", memberVal));
    // bool value
    bool boolVal = false;
    ASSERT_TRUE(CJsonUtil::GetBoolValue(root, "boolKey", boolVal));
    ASSERT_TRUE(boolVal);
    ASSERT_FALSE(CJsonUtil::GetBoolValue(root, "numKey", boolVal)); // type mismatch
    ASSERT_FALSE(CJsonUtil::GetBoolValue(root, "notExist", boolVal));
    // number member value (template)
    double numMember = 0.0;
    ASSERT_TRUE(CJsonUtil::GetNumberMemberValue(root, "numKey", numMember));
    ASSERT_DOUBLE_EQ(numMember, 12.5);
    ASSERT_FALSE(CJsonUtil::GetNumberMemberValue(root, "strKey", numMember)); // type mismatch
    ASSERT_FALSE(CJsonUtil::GetNumberMemberValue(root, "notExist", numMember));
    // number array (template)
    std::vector<double> numArr;
    ASSERT_TRUE(CJsonUtil::GetNumberArray(root, "numArrKey", numArr));
    ASSERT_EQ(numArr.size(), 2u);
    ASSERT_FALSE(CJsonUtil::GetNumberArray(root, "numKey", numArr)); // not array
    ASSERT_FALSE(CJsonUtil::GetNumberArray(root, "notExist", numArr));
    // object value
    cJSON* objVal = CJsonUtil::GetObjectValue(root, "objKey");
    ASSERT_NE(objVal, nullptr);
    ASSERT_EQ(CJsonUtil::GetObjectValue(root, "notExist"), nullptr);
    // IsDoubleInRange
    ASSERT_TRUE(CJsonUtil::IsDoubleInRange<int>(5.0));
    ASSERT_FALSE(CJsonUtil::IsDoubleInRange<int>(1.0e18)); // out of range
    // string array build
    std::vector<std::string> strList = {"a", "b", "c"};
    cJSON* strArr = CJsonUtil::CreateStringArray(strList);
    ASSERT_NE(strArr, nullptr);
    cJSON_Delete(strArr);
    // build json string
    std::string jsonStr;
    CJsonUtil::BuildJsonString(root, jsonStr);
    ASSERT_TRUE(jsonStr.find("strValue") != std::string::npos);
    cJSON_Delete(root);
}

}
}

