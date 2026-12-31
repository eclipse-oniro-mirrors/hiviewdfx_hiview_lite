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

#include "utility_common_utils_test.h"

#include <fcntl.h>
#include <unistd.h>

#include "calc_fingerprint.h"
#include "cjson_util.h"
#include "common_utils.h"
#include "file_util.h"

using namespace std;

namespace OHOS {
namespace HiviewDFX {
namespace {
const char LOG_FILE_PATH[] = "/data/test/hiview_utility_test/";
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
    std::string fullName = CommonUtils::GetProcFullNameByPid(myPid);
    ASSERT_FALSE(fullName.empty());
    ASSERT_TRUE(CommonUtils::GetProcNameByPid(-1).empty());
    ASSERT_TRUE(CommonUtils::GetProcFullNameByPid(-1).empty());
    ASSERT_TRUE(CommonUtils::IsPidExist(myPid));
    ASSERT_FALSE(CommonUtils::IsPidExist(-1));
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
    cJSON_Delete(root);
}

/**
 * @tc.name: CJsonUtilApiTest002
 * @tc.desc: Test array, object and build interfaces of CJsonUtil
 * @tc.type: FUNC
 */
HWTEST_F(UtilityCommonUtilsTest, CJsonUtilApiTest002, testing::ext::TestSize.Level3)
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

    // number array via GetArrayValue (lite CJsonUtil trims GetNumberArray)
    cJSON* numArrObj = CJsonUtil::GetArrayValue(root, "numArrKey");
    ASSERT_NE(numArrObj, nullptr);
    std::vector<double> numArr;
    cJSON* arrItem = nullptr;
    cJSON_ArrayForEach(arrItem, numArrObj) {
        ASSERT_TRUE(cJSON_IsNumber(arrItem));
        numArr.emplace_back(cJSON_GetNumberValue(arrItem));
    }
    ASSERT_EQ(numArr.size(), 2u);
    ASSERT_EQ(CJsonUtil::GetArrayValue(root, "numKey"), nullptr); // not array
    ASSERT_EQ(CJsonUtil::GetArrayValue(root, "notExist"), nullptr);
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
