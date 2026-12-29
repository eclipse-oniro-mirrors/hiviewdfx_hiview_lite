/*
 * Copyright (c) 2021-2026 Huawei Device Co., Ltd.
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

#include "base_utility_unit_test.h"

#include <fcntl.h>
#include <unistd.h>

#include <cmath>
#include <fstream>
#include <limits>
#include <thread>
#include <vector>
#include <string>

#include "cjson_util.h"
#include "common_utils.h"
#include "file_util.h"
#include "hiview_db_util.h"
#include "hiview_zip_util.h"
#include "string_util.h"
#include "time_util.h"

namespace OHOS {
namespace HiviewDFX {

void BaseUtilityUnitTest::SetUpTestCase()
{
}

void BaseUtilityUnitTest::TearDownTestCase()
{
}

void BaseUtilityUnitTest::SetUp()
{
}

void BaseUtilityUnitTest::TearDown()
{
}

/**
 * @tc.name: BaseUtilityUnitTest001
 * @tc.desc: Test ConvertVectorToStr defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest001, testing::ext::TestSize.Level3)
{
    std::vector<std::string> origins;
    origins.emplace_back("1");
    origins.emplace_back("2");
    origins.emplace_back("3");
    std::string split = ":";
    auto ret = StringUtil::ConvertVectorToStr(origins, split);
    ASSERT_EQ("1:2:3", ret);
}

/**
 * @tc.name: BaseUtilityUnitTest002
 * @tc.desc: Test ReplaceStr defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest002, testing::ext::TestSize.Level3)
{
    std::string str = "src123src";
    std::string emptySrc;
    std::string src = "src";
    std::string src1 = "src9";
    std::string dest = "dest";
    auto ret = StringUtil::ReplaceStr(str, emptySrc, dest);
    ASSERT_EQ(ret, str);
    ret = StringUtil::ReplaceStr(str, src, dest);
    ASSERT_EQ(ret, "dest123dest");
    ret = StringUtil::ReplaceStr(str, src1, dest);
    ASSERT_EQ(ret, "src123src");
}

/**
 * @tc.name: BaseUtilityUnitTest003
 * @tc.desc: Test StrToInt defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest003, testing::ext::TestSize.Level3)
{
    auto intVal1 = -1;
    auto intVal2 = 234;
    auto ret = StringUtil::StrToInt(std::to_string(intVal1));
    ASSERT_EQ(intVal1, ret);
    ret = StringUtil::StrToInt(std::to_string(intVal2));
    ASSERT_EQ(intVal2, ret);
}

/**
 * @tc.name: BaseUtilityUnitTest004
 * @tc.desc: Test StrToInt64 defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest004, testing::ext::TestSize.Level3)
{
    auto int64Val1 = static_cast<int64_t>(-1);
    auto int64Val2 = static_cast<int64_t>(234);
    int64_t value = 0;

    auto ret = StringUtil::StrToInt64(std::to_string(int64Val1), value);
    ASSERT_EQ(ret, true);
    ASSERT_EQ(int64Val1, value);

    value = 0;
    ret = StringUtil::StrToInt64(std::to_string(int64Val2), value);
    ASSERT_EQ(ret, true);
    ASSERT_EQ(int64Val2, value);

    value = 0;
    ret = StringUtil::StrToInt64("a66", value);
    ASSERT_EQ(ret, false);
    ASSERT_EQ(0, value);
}

/**
 * @tc.name: BaseUtilityUnitTest007
 * @tc.desc: Test GetLeft/RightSubstr defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest007, testing::ext::TestSize.Level3)
{
    std::string origin = "left:right";
    auto ret = StringUtil::GetLeftSubstr(origin, ":");
    ASSERT_EQ("left", ret);
    ret = StringUtil::GetLeftSubstr(origin, "v");
    ASSERT_EQ("left:right", ret);
    ret = StringUtil::GetRightSubstr(origin, ":");
    ASSERT_EQ("right", ret);
    StringUtil::GetRightSubstr(origin, "v");
    ASSERT_EQ("right", ret);
}

/**
 * @tc.name: BaseUtilityUnitTest008
 * @tc.desc: Test GetRleft/RrightSubstr defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest008, testing::ext::TestSize.Level3)
{
    std::string origin = "left:right";
    auto ret = StringUtil::GetRleftSubstr(origin, ":");
    ASSERT_EQ("left", ret);
    ret = StringUtil::GetRleftSubstr(origin, "v");
    ASSERT_EQ("left:right", ret);
    ret = StringUtil::GetRrightSubstr(origin, ":");
    ASSERT_EQ("right", ret);
    StringUtil::GetRrightSubstr(origin, "v");
    ASSERT_EQ("right", ret);
}

/**
 * @tc.name: BaseUtilityUnitTest009
 * @tc.desc: Test EraseString defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest009, testing::ext::TestSize.Level3)
{
    std::string input = "123abc123def123g";
    std::string toErase = "123";
    auto ret = StringUtil::EraseString(input, toErase);
    ASSERT_EQ("abcdefg", ret);
}

/**
 * @tc.name: BaseUtilityUnitTest010
 * @tc.desc: Test GetMidSubstr defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest010, testing::ext::TestSize.Level3)
{
    std::string input = "123abc678";
    std::string begin1 = "1234";
    std::string begin2 = "123";
    std::string end1 = "5678";
    std::string end2 = "678";
    auto ret = StringUtil::GetMidSubstr(input, begin1, end1);
    ASSERT_EQ("", ret);
    ret = StringUtil::GetMidSubstr(input, begin2, end1);
    ASSERT_EQ("", ret);
    ret = StringUtil::GetMidSubstr(input, begin2, end2);
    ASSERT_EQ("abc", ret);
}

/**
 * @tc.name: BaseUtilityUnitTest011
 * @tc.desc: Test VectorToString defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest011, testing::ext::TestSize.Level3)
{
    std::vector<std::string> origin = {
        "123", "", "456"
    };
    auto ret = StringUtil::VectorToString(origin, true, ":");
    ASSERT_EQ("456:123:", ret);
    ret = StringUtil::VectorToString(origin, false, ":");
    ASSERT_EQ("123:456:", ret);
}

/**
 * @tc.name: BaseUtilityUnitTest012
 * @tc.desc: Test StringToUl/Double defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest012, testing::ext::TestSize.Level3)
{
    auto ret1 = StringUtil::StringToUl(std::to_string(ULONG_MAX));
    ASSERT_EQ(0, ret1);
    auto ulVal1 = 123;
    ret1 = StringUtil::StringToUl(std::to_string(ulVal1));
    ASSERT_EQ(ulVal1, ret1);
    double standard = 0;
    auto ret2 = StringUtil::StringToDouble("");
    ASSERT_TRUE(fabs(ret2 - standard) < std::numeric_limits<double>::epsilon());
    ret2 = StringUtil::StringToDouble("abc");
    ASSERT_TRUE(fabs(ret2 - standard) < std::numeric_limits<double>::epsilon());
    double origin = 3.3;
    ret2 = StringUtil::StringToDouble(std::to_string(origin));
    ASSERT_TRUE(fabs(ret2 - origin) < std::numeric_limits<double>::epsilon());
}

/**
 * @tc.name: BaseUtilityUnitTest014
 * @tc.desc: Test Escape/UnescapeJsonStringValue defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest014, testing::ext::TestSize.Level3)
{
    std::string origin1 = "abcd1234456\\\"\b\f\n\r\t";
    auto escapedStr = StringUtil::EscapeJsonStringValue(origin1);
    ASSERT_EQ("abcd1234456\\\\\\\"\\b\\f\\n\\r\\t", escapedStr);
    std::string origin2 = "/abcd1234456\\\"\b\f\n\r\t";
    auto unescapedStr = StringUtil::UnescapeJsonStringValue(origin2);
    ASSERT_EQ("/abcd1234456\"\b\f\n\r\t", unescapedStr);
}

/**
 * @tc.name: BaseUtilityUnitTest015
 * @tc.desc: Test SplitStr defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueI651IG
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest015, testing::ext::TestSize.Level3)
{
    std::string origin = "1234:5678:abcd";
    auto ret1 = StringUtil::SplitStr(origin, ':');
    size_t expectSize = 3;
    ASSERT_TRUE(ret1.size() == expectSize);
    auto element = ret1.front();
    ASSERT_EQ("1234", element);
    ret1.pop_front();
    element = ret1.front();
    ASSERT_EQ("5678", element);
    ret1.pop_front();
    element = ret1.front();
    ASSERT_EQ("abcd", element);
    ret1.pop_front();
    std::vector<std::string> ret2;
    StringUtil::SplitStr(origin, ":", ret2);
    ASSERT_TRUE(ret2.size() == expectSize);
}

/**
 * @tc.name: BaseUtilityUnitTest016
 * @tc.desc: Test HideDeviceId defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest016, testing::ext::TestSize.Level3)
{
    std::string originStr1 = "TEST_VAL_ABBBBB123BBBDASDDASDASDASDASDASDASDSADASDSDSADSASAD333444422_V";
    auto ret = StringUtil::HideDeviceIdInfo(originStr1);
    ASSERT_EQ(ret, "TEST_VAL_******_V");
    originStr1 = "TEST_VAL_ABBBBB123BBBDASDDASDASDASDASDASDASDSADASDSDSADSASAD333444422ABCDE_V";
    ret = StringUtil::HideDeviceIdInfo(originStr1);
    ASSERT_EQ(ret, "TEST_VAL_******_V");
    originStr1 = "TEST_VAL_ABBBBB123BBBDASDDASDASDASDASDASDASDSADASDSDSADSASAD33344442_V";
    ret = StringUtil::HideDeviceIdInfo(originStr1);
    ASSERT_EQ(ret, "TEST_VAL_ABBBBB123BBBDASDDASDASDASDASDASDASDSADASDSDSADSASAD33344442_V");
    originStr1 = "TEST_VAL_ABBBBB123BBBDASDDASDASDASDASDASDASDSADASDSDSADSASAD333444422ABCDEF_V";
    ret = StringUtil::HideDeviceIdInfo(originStr1);
    ASSERT_EQ(ret, "TEST_VAL_ABBBBB123BBBDASDDASDASDASDASDASDASDSADASDSDSADSASAD333444422ABCDEF_V");
}

/**
 * @tc.name: BaseUtilityUnitTest017
 * @tc.desc: Test IsValidRegex defined in namespace StringUtil
 * @tc.type: FUNC
 * @tc.require: issueIAWMX3
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest017, testing::ext::TestSize.Level3)
{
    ASSERT_TRUE(!StringUtil::IsValidRegex("[a-z]+("));
}

/**
 * @tc.name: BaseUtilityUnitTest021
 * @tc.desc: Test GetDeviceValidSize defined in namespace FileUtil
 * @tc.type: FUNC
 * @tc.require: issueIC8IZD
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest021, testing::ext::TestSize.Level3)
{
    double size = FileUtil::GetDeviceValidSize("/data");
    ASSERT_TRUE(size > 0);
    size = FileUtil::GetDeviceValidSize("/test");
    ASSERT_EQ(size, 0);
}

namespace {
constexpr char JSON_CONTENT[] = "{\"num\":12,\"dbl\":1.5,\"str\":\"abc\",\"txt\":\"bad\","
    "\"arr\":[\"a\",1,\"b\"],\"empty\":[],\"obj\":{\"k\":1},\"flag\":true,\"off\":false}";
}

/**
 * @tc.name: BaseUtilityUnitTest031
 * @tc.desc: Test number and string getters defined in namespace CJsonUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest031, testing::ext::TestSize.Level3)
{
    cJSON* root = cJSON_Parse(JSON_CONTENT);
    ASSERT_NE(root, nullptr);
    cJSON* array = CJsonUtil::GetArrayValue(root, "arr");
    ASSERT_NE(array, nullptr);

    ASSERT_EQ(CJsonUtil::GetIntValue(nullptr, "num", 3), 3);
    ASSERT_EQ(CJsonUtil::GetIntValue(array, "num", 3), 3);
    ASSERT_EQ(CJsonUtil::GetIntValue(root, "missing", 3), 3);
    ASSERT_EQ(CJsonUtil::GetIntValue(root, "str", 3), 3);
    ASSERT_EQ(CJsonUtil::GetIntValue(root, "num", 3), 12);

    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(nullptr, "dbl", 2.5), 2.5);
    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(array, "dbl", 2.5), 2.5);
    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(root, "missing", 2.5), 2.5);
    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(root, "str", 2.5), 2.5);
    ASSERT_DOUBLE_EQ(CJsonUtil::GetDoubleValue(root, "dbl", 2.5), 1.5);

    ASSERT_EQ(CJsonUtil::GetStringValue(nullptr, "str"), "");
    ASSERT_EQ(CJsonUtil::GetStringValue(array, "str"), "");
    ASSERT_EQ(CJsonUtil::GetStringValue(root, "missing"), "");
    ASSERT_EQ(CJsonUtil::GetStringValue(root, "num"), "");
    ASSERT_EQ(CJsonUtil::GetStringValue(root, "str"), "abc");
    cJSON_Delete(root);
}

/**
 * @tc.name: BaseUtilityUnitTest032
 * @tc.desc: Test array and object getters defined in namespace CJsonUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest032, testing::ext::TestSize.Level3)
{
    cJSON* root = cJSON_Parse(JSON_CONTENT);
    ASSERT_NE(root, nullptr);

    std::vector<std::string> dest;
    CJsonUtil::GetStringArray(nullptr, "arr", dest);
    CJsonUtil::GetStringArray(root, "missing", dest);
    CJsonUtil::GetStringArray(root, "num", dest);
    CJsonUtil::GetStringArray(root, "empty", dest);
    ASSERT_TRUE(dest.empty());
    CJsonUtil::GetStringArray(root, "arr", dest);
    ASSERT_EQ(dest.size(), static_cast<size_t>(2));
    ASSERT_EQ(dest[1], "b");

    ASSERT_EQ(CJsonUtil::GetObjectValue(nullptr, "obj"), nullptr);
    ASSERT_EQ(CJsonUtil::GetObjectValue(root, "missing"), nullptr);
    ASSERT_EQ(CJsonUtil::GetObjectValue(root, "num"), nullptr);
    ASSERT_NE(CJsonUtil::GetObjectValue(root, "obj"), nullptr);

    ASSERT_EQ(CJsonUtil::GetArrayValue(nullptr, "arr"), nullptr);
    ASSERT_EQ(CJsonUtil::GetArrayValue(root, "missing"), nullptr);
    ASSERT_EQ(CJsonUtil::GetArrayValue(root, "num"), nullptr);
    cJSON_Delete(root);
}

/**
 * @tc.name: BaseUtilityUnitTest033
 * @tc.desc: Test bool getter, array creator and json printers of CJsonUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest033, testing::ext::TestSize.Level3)
{
    cJSON* root = cJSON_Parse(JSON_CONTENT);
    ASSERT_NE(root, nullptr);
    bool flag = false;
    ASSERT_FALSE(CJsonUtil::GetBoolValue(nullptr, "flag", flag));
    ASSERT_FALSE(CJsonUtil::GetBoolValue(root, "missing", flag));
    ASSERT_FALSE(CJsonUtil::GetBoolValue(root, "num", flag));
    ASSERT_TRUE(CJsonUtil::GetBoolValue(root, "flag", flag));
    ASSERT_TRUE(flag);
    ASSERT_TRUE(CJsonUtil::GetBoolValue(root, "off", flag));
    ASSERT_FALSE(flag);

    std::string value;
    ASSERT_FALSE(CJsonUtil::GetStringMemberValue(nullptr, "str", value));
    ASSERT_FALSE(CJsonUtil::GetStringMemberValue(root, "missing", value));
    ASSERT_FALSE(CJsonUtil::GetStringMemberValue(root, "num", value));
    ASSERT_TRUE(CJsonUtil::GetStringMemberValue(root, "str", value));
    ASSERT_EQ(value, "abc");
    cJSON_Delete(root);

    cJSON* arrayRoot = CJsonUtil::CreateStringArray({"a", "b"});
    ASSERT_NE(arrayRoot, nullptr);
    ASSERT_EQ(cJSON_GetArraySize(arrayRoot), 2);
    std::string jsonStr;
    CJsonUtil::BuildJsonString(arrayRoot, jsonStr);
    ASSERT_EQ(jsonStr, "[\"a\",\"b\"]");
    CJsonUtil::BuildJsonString(nullptr, jsonStr);
    cJSON_Delete(arrayRoot);

    ASSERT_EQ(CJsonUtil::ParseJsonRoot("/tmp/hiview_cjson_not_exist.json"), nullptr);
}

/**
 * @tc.name: BaseUtilityUnitTest034
 * @tc.desc: Test process name and pid helpers defined in namespace CommonUtils
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest034, testing::ext::TestSize.Level3)
{
    std::string procName = CommonUtils::GetProcNameByPid(getpid());
    ASSERT_TRUE(procName.size() < static_cast<size_t>(BUF_SIZE_256));

    std::string fullName = CommonUtils::GetProcFullNameByPid(getpid());
    ASSERT_FALSE(fullName.empty());
    ASSERT_EQ(CommonUtils::GetProcFullNameByPid(-1), "");

    ASSERT_TRUE(CommonUtils::IsPidExist(getpid()));
    ASSERT_FALSE(CommonUtils::IsPidExist(-1));

    ASSERT_EQ(CommonUtils::GetPidByProcessName(""), static_cast<pid_t>(-1));
    ASSERT_EQ(CommonUtils::GetPidByProcessName(fullName), getpid());

    int32_t uid = 200001;
    ASSERT_EQ(CommonUtils::GetTransformedUid(uid), 1);
}

/**
 * @tc.name: BaseUtilityUnitTest035
 * @tc.desc: Test WriteCommandResultToFile with invalid and valid commands
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest035, testing::ext::TestSize.Level3)
{
    ASSERT_EQ(CommonUtils::WriteCommandResultToFile(-1, "", {}), -1);
    ASSERT_EQ(CommonUtils::WriteCommandResultToFile(-1, "/nonexistent_cmd", {}), 1);
    ASSERT_EQ(CommonUtils::WriteCommandResultToFile(STDOUT_FILENO, "/nonexistent_cmd", {}), 1);

    std::string selfPath = FileUtil::ReadSymlink("/proc/self/exe");
    ASSERT_FALSE(selfPath.empty());
    ASSERT_TRUE(CommonUtils::IsSpecificCmdExist(selfPath));
    ASSERT_FALSE(CommonUtils::IsSpecificCmdExist("/nonexistent_cmd"));

    std::string outPath = "/tmp/hiview_cmd_result.txt";
    int fd = open(outPath.c_str(), O_CREAT | O_RDWR | O_TRUNC, FileUtil::FILE_PERM_600);
    ASSERT_TRUE(fd > 0);
    int ret = CommonUtils::WriteCommandResultToFile(fd, selfPath, {"hiview_cmd", "--gtest_list_tests"});
    ASSERT_EQ(ret, 0);
    close(fd);
    std::string content;
    ASSERT_TRUE(FileUtil::LoadStringFromFile(outPath, content));
    ASSERT_FALSE(content.empty());
    (void)FileUtil::RemoveFile(outPath);
}

/**
 * @tc.name: BaseUtilityUnitTest036
 * @tc.desc: Test CreateExportFile and GetDirRegexFiles with a real directory
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest036, testing::ext::TestSize.Level3)
{
    std::string dir = "/tmp/hiview_export_dir";
    (void)FileUtil::ForceRemoveDirectory(dir);
    std::string first = CommonUtils::CreateExportFile(dir, 2, "test_", ".txt");
    ASSERT_FALSE(first.empty());
    std::string second = CommonUtils::CreateExportFile(dir, 2, "test_", ".txt");
    ASSERT_FALSE(second.empty());
    ASSERT_NE(first, second);
    std::string third = CommonUtils::CreateExportFile(dir, 2, "test_", ".txt");
    ASSERT_FALSE(third.empty());
    std::string withPid = CommonUtils::CreateExportFile(dir, 2, "test_", ".txt", "100");
    ASSERT_FALSE(withPid.empty());

    std::vector<std::string> files;
    CommonUtils::GetDirRegexFiles(dir, "test_", files, "100");
    ASSERT_FALSE(files.empty());
    files.clear();
    CommonUtils::GetDirRegexFiles(dir + "_nonexistent", "test_", files);
    ASSERT_TRUE(files.empty());

    ASSERT_EQ(CommonUtils::CreateExportFile("/proc/hiview_nonexistent_dir/x", 2, "test_", ".txt"), "");
    (void)FileUtil::ForceRemoveDirectory(dir);
}

namespace {
constexpr char DIR_TEST_PATH[] = "/tmp/hiview_dir_test";
constexpr char DIR_TEST_SUB[] = "/tmp/hiview_dir_test/sub";

void PrepareDirTree()
{
    (void)FileUtil::ForceRemoveDirectory(DIR_TEST_PATH);
    (void)FileUtil::ForceCreateDirectory(DIR_TEST_SUB);
    (void)FileUtil::SaveStringToFile("/tmp/hiview_dir_test/a.txt", "a");
    (void)FileUtil::SaveStringToFile("/tmp/hiview_dir_test/sub/b.txt", "b");
}
}

/**
 * @tc.name: BaseUtilityUnitTest037
 * @tc.desc: Test directory listing interfaces of FileUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest037, testing::ext::TestSize.Level3)
{
    PrepareDirTree();
    std::vector<std::string> files;
    FileUtil::GetDirFiles(DIR_TEST_PATH, files, true);
    ASSERT_EQ(files.size(), static_cast<size_t>(2));
    files.clear();
    FileUtil::GetDirFiles(DIR_TEST_PATH, files, false);
    ASSERT_EQ(files.size(), static_cast<size_t>(2));
    files.clear();
    FileUtil::GetDirFiles("/tmp/hiview_dir_nonexistent", files, true);
    ASSERT_TRUE(files.empty());

    std::vector<std::string> dirs;
    FileUtil::GetDirDirs(DIR_TEST_PATH, dirs);
    ASSERT_EQ(dirs.size(), static_cast<size_t>(1));
    FileUtil::GetDirDirs("/tmp/hiview_dir_nonexistent", dirs);
    ASSERT_EQ(dirs.size(), static_cast<size_t>(1));

    std::vector<std::pair<std::string, struct stat>> infos;
    FileUtil::GetDirFileInfos(DIR_TEST_PATH, infos);
    ASSERT_EQ(infos.size(), static_cast<size_t>(1));
    FileUtil::GetDirFileInfos("/tmp/hiview_dir_nonexistent", infos);
    ASSERT_EQ(infos.size(), static_cast<size_t>(1));
    (void)FileUtil::ForceRemoveDirectory(DIR_TEST_PATH);
}

/**
 * @tc.name: BaseUtilityUnitTest038
 * @tc.desc: Test file creation, copy and permission interfaces of FileUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest038, testing::ext::TestSize.Level3)
{
    std::string path = "/tmp/hiview_file_test.txt";
    (void)FileUtil::RemoveFile(path);
    ASSERT_EQ(FileUtil::CreateFile(path, FileUtil::FILE_PERM_600), 0);
    ASSERT_EQ(FileUtil::CreateFile(path, FileUtil::FILE_PERM_600), 0);
    ASSERT_EQ(FileUtil::CreateFile("/tmp/hiview_no_dir/x.txt"), -1);
    ASSERT_EQ(FileUtil::GetFileSize(path), static_cast<uint64_t>(0));

    ASSERT_TRUE(FileUtil::ChangeModeFile(path, FileUtil::FILE_PERM_755));
    ASSERT_FALSE(FileUtil::ChangeModeFile("/tmp/hiview_no_file", FileUtil::FILE_PERM_755));

    std::string copyPath = "/tmp/hiview_file_copy.txt";
    ASSERT_EQ(FileUtil::CopyFile(path, copyPath), 0);
    ASSERT_EQ(FileUtil::CopyFile("/tmp/hiview_no_src", copyPath), -1);
    ASSERT_EQ(FileUtil::CopyFile(path, "/tmp/hiview_no_dir/y.txt"), -1);
    ASSERT_EQ(FileUtil::CopyFileFast(path, copyPath), 0);
    ASSERT_EQ(FileUtil::CopyFileFast("/tmp/hiview_no_src", copyPath), -1);
    ASSERT_EQ(FileUtil::CopyFileFast(path, "/tmp/hiview_no_dir/z.txt"), -1);

    ASSERT_TRUE(FileUtil::RemoveFile(copyPath));
    ASSERT_TRUE(FileUtil::RemoveFile(copyPath));
    ASSERT_TRUE(FileUtil::RenameFile(path, copyPath));
    ASSERT_FALSE(FileUtil::RenameFile("/tmp/hiview_no_src", copyPath));
    ASSERT_TRUE(FileUtil::RemoveFile(copyPath));
}

/**
 * @tc.name: BaseUtilityUnitTest039
 * @tc.desc: Test CopyFileFast with a truncated file size
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest039, testing::ext::TestSize.Level3)
{
    std::string src = "/tmp/hiview_copy_src.txt";
    std::string des = "/tmp/hiview_copy_des.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(src, "0123456789"));
    ASSERT_EQ(FileUtil::CopyFileFast(src, des, 4), 0);
    std::string content;
    ASSERT_TRUE(FileUtil::LoadStringFromFile(des, content));
    ASSERT_EQ(content, "0123\n[truncated]");
    ASSERT_EQ(FileUtil::GetFileSize(des), static_cast<uint64_t>(16));
    (void)FileUtil::RemoveFile(src);
    (void)FileUtil::RemoveFile(des);
}

/**
 * @tc.name: BaseUtilityUnitTest040
 * @tc.desc: Test path resolving interfaces of FileUtil
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest040, testing::ext::TestSize.Level3)
{
    ASSERT_FALSE(FileUtil::RealPath("/tmp").empty());
    ASSERT_EQ(FileUtil::RealPath("hiview_no_slash"), "");
    ASSERT_EQ(FileUtil::RealPath("/tmp_hiview_no_dir/file"), "");
    std::string missing = FileUtil::RealPath("/tmp/hiview_no_file");
    ASSERT_TRUE(missing.find("hiview_no_file") != std::string::npos);

    std::string linkPath = "/tmp/hiview_link_test";
    (void)FileUtil::RemoveFile(linkPath);
    ASSERT_TRUE(symlink("/tmp", linkPath.c_str()) == 0);
    ASSERT_TRUE(FileUtil::IsSymlink(linkPath));
    ASSERT_EQ(FileUtil::ReadSymlink(linkPath), "/tmp");
    (void)FileUtil::RemoveFile(linkPath);
    ASSERT_FALSE(FileUtil::IsSymlink("/tmp/hiview_no_file"));

    ASSERT_FALSE(FileUtil::IsLegalPath("./hiview"));
    ASSERT_FALSE(FileUtil::IsLegalPath("/tmp/../hiview"));
    ASSERT_TRUE(FileUtil::IsLegalPath("/tmp/hiview"));

    std::string xattrValue;
    ASSERT_FALSE(FileUtil::GetDirXattr("/tmp/hiview_no_dir", "user.hiview", xattrValue));
}

/**
 * @tc.name: BaseUtilityUnitTest041
 * @tc.desc: Test GetLastLine with different file contents and max lengths
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest041, testing::ext::TestSize.Level3)
{
    std::string path = "/tmp/hiview_last_line_test.txt";
    ASSERT_TRUE(FileUtil::SaveStringToFile(path, "aaa\nbbb\nccc\n"));
    std::ifstream fin(path.c_str());
    ASSERT_TRUE(fin.is_open());
    fin.seekg(0, std::ios::end);
    std::string line;
    ASSERT_TRUE(FileUtil::GetLastLine(fin, line, 16));
    ASSERT_EQ(line, "ccc");

    fin.seekg(0, std::ios::end);
    ASSERT_FALSE(FileUtil::GetLastLine(fin, line, 1));
    fin.seekg(0, std::ios::beg);
    ASSERT_FALSE(FileUtil::GetLastLine(fin, line, 16));
    fin.close();

    const std::string noFile = "/tmp/hiview_no_such_file_for_last_line";
    ASSERT_TRUE(FileUtil::GetFirstLine(noFile).empty());
    std::ifstream emptyIn(noFile.c_str());
    ASSERT_FALSE(emptyIn.is_open());
    ASSERT_FALSE(FileUtil::GetLastLine(emptyIn, line, 16));
    (void)FileUtil::RemoveFile(path);
}

/**
 * @tc.name: BaseUtilityUnitTest042
 * @tc.desc: Test zip and unzip utilities with normal and invalid inputs
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest042, testing::ext::TestSize.Level3)
{
    std::string src = "/tmp/hiview_zip_src.txt";
    std::string content = "zip content 12345";
    std::string emptySrc = "/tmp/hiview_zip_empty.txt";
    std::string zipPath = "/tmp/hiview_zip_test.zip";
    (void)FileUtil::SaveStringToFile(src, content);
    (void)FileUtil::RemoveFile(emptySrc);
    (void)FileUtil::CreateFile(emptySrc);
    (void)FileUtil::RemoveFile(zipPath);
    {
        HiviewZipUnit zipUnit(zipPath);
        ASSERT_EQ(zipUnit.AddFileInZip(src, ZipFileLevel::KEEP_NONE_PARENT_PATH), 0);
        ASSERT_EQ(zipUnit.AddFileInZip(emptySrc, ZipFileLevel::KEEP_NONE_PARENT_PATH), 0);
        // missing source file
        ASSERT_EQ(zipUnit.AddFileInZip("/tmp/hiview_no_zip_src.txt",
            ZipFileLevel::KEEP_NONE_PARENT_PATH), 1001); // 1001: get handle error
    }
    // zip in a directory that cannot be created
    {
        HiviewZipUnit badZip("/proc/hiview_no_dir/x.zip");
        ASSERT_EQ(badZip.AddFileInZip(src, ZipFileLevel::KEEP_NONE_PARENT_PATH), 1005); // 1005: create error
    }
    ASSERT_TRUE(FileUtil::FileExists(zipPath));

    std::string dstDir = "/tmp/hiview_unzip_dir/";
    (void)FileUtil::ForceRemoveDirectory(dstDir);
    {
        HiviewUnzipUnit unzipUnit(zipPath, dstDir);
        ASSERT_TRUE(unzipUnit.UnzipFile());
    }
    std::string outContent;
    ASSERT_TRUE(FileUtil::LoadStringFromFile(dstDir + "hiview_zip_src.txt", outContent));
    ASSERT_EQ(outContent, content);
    // unzip a missing zip file
    {
        HiviewUnzipUnit missUnzip("/tmp/hiview_no_such.zip", dstDir);
        ASSERT_FALSE(missUnzip.UnzipFile());
    }
    // unzip into a directory that cannot be created
    {
        HiviewUnzipUnit badDirUnzip(zipPath, "/proc/hiview_no_dir/");
        ASSERT_FALSE(badDirUnzip.UnzipFile());
    }
    (void)FileUtil::ForceRemoveDirectory(dstDir);
    (void)FileUtil::RemoveFile(src);
    (void)FileUtil::RemoveFile(emptySrc);
    (void)FileUtil::RemoveFile(zipPath);
}

/**
 * @tc.name: BaseUtilityUnitTest043
 * @tc.desc: Test db file utilities with date parsing, upload moving and aging
 * @tc.type: FUNC
 * @tc.require: issueIAR8QU
 */
HWTEST_F(BaseUtilityUnitTest, BaseUtilityUnitTest043, testing::ext::TestSize.Level3)
{
    // file name by date and date parsing branches
    std::string fileName = HiviewDbUtil::CreateFileNameByDate("log_");
    ASSERT_NE(fileName.find("log_"), std::string::npos);
    ASSERT_NE(fileName.find(".db"), std::string::npos);
    ASSERT_EQ(HiviewDbUtil::GetDateFromDbFile(""), "");
    ASSERT_EQ(HiviewDbUtil::GetDateFromDbFile("/a/nounderscore.db"), "");
    ASSERT_EQ(HiviewDbUtil::GetDateFromDbFile("/a/no_dot_x"), "");
    ASSERT_EQ(HiviewDbUtil::GetDateFromDbFile("/a/log_20260101.db"), "20260101");

    // init upload path branches
    std::string uploadPath = "already_set";
    ASSERT_TRUE(HiviewDbUtil::InitDbUploadPath("/tmp/x.db", uploadPath));
    uploadPath.clear();
    ASSERT_FALSE(HiviewDbUtil::InitDbUploadPath("", uploadPath));
    ASSERT_TRUE(uploadPath.empty());
    std::string dir = "/tmp/hiview_db_util_test";
    (void)FileUtil::ForceRemoveDirectory(dir);
    ASSERT_TRUE(FileUtil::ForceCreateDirectory(dir));
    std::string dbPath = dir + "/log_20260101.db";
    ASSERT_TRUE(FileUtil::SaveStringToFile(dbPath, "db"));
    ASSERT_TRUE(HiviewDbUtil::InitDbUploadPath(dbPath, uploadPath));
    ASSERT_NE(uploadPath.find("upload"), std::string::npos);
    std::string failPath;
    ASSERT_FALSE(HiviewDbUtil::InitDbUploadPath("/proc/hiview_no_dir/x.db", failPath));

    // move db files: db files are copied to upload, sidecar files are removed
    (void)FileUtil::SaveStringToFile(dir + "/log_20260101.db", "db");
    (void)FileUtil::SaveStringToFile(dir + "/log_20260101.db-wal", "wal");
    (void)FileUtil::SaveStringToFile(dir + "/log_20260101.db-shm", "shm");
    HiviewDbUtil::MoveDbFilesToUploadDir(dbPath, uploadPath);
    ASSERT_FALSE(FileUtil::FileExists(dir + "/log_20260101.db"));
    ASSERT_FALSE(FileUtil::FileExists(dir + "/log_20260101.db-wal"));
    ASSERT_TRUE(FileUtil::FileExists(uploadPath + "/log_20260101.db"));
    // moving a missing db file fails on the copy step
    HiviewDbUtil::MoveDbFileToUploadDir(dir + "/no_such.db", uploadPath);
    // the copy leaves an empty file, clean it before aging
    (void)FileUtil::RemoveFile(uploadPath + "/no_such.db");

    // age upload files beyond the limit
    ASSERT_TRUE(FileUtil::SaveStringToFile(uploadPath + "/log_20260102.db", "db2"));
    HiviewDbUtil::TryToAgeUploadDbFiles(uploadPath, 1);
    ASSERT_FALSE(FileUtil::FileExists(uploadPath + "/log_20260101.db"));
    ASSERT_TRUE(FileUtil::FileExists(uploadPath + "/log_20260102.db"));
    HiviewDbUtil::TryToAgeUploadDbFiles(uploadPath, 5);
    ASSERT_TRUE(FileUtil::FileExists(uploadPath + "/log_20260102.db"));
    (void)FileUtil::ForceRemoveDirectory(dir);
}

} // namespace HiviewDFX
} // namespace OHOS
