/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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
#include "event_scan_handler_test.h"

#include <sys/time.h>

#include "event_delete_handler.h"
#include "event_scan_handler.h"
#include "file_util.h"

using namespace testing::ext;
using namespace OHOS::HiviewDFX;

namespace {
const std::string TEST_DIR = "/data/test/event_scan_handler_test/";
const std::string EXPIRED_FILE = TEST_DIR + "HSE_export_expired.zip";
const std::string KEEP_FILE = TEST_DIR + "normal_kept.log";
}

void EventScanHandlerTest::SetUpTestCase()
{
    FileUtil::ForceCreateDirectory(TEST_DIR);
}

void EventScanHandlerTest::TearDownTestCase()
{
    FileUtil::RemoveFile(KEEP_FILE);
}

void EventScanHandlerTest::SetUp()
{
}

void EventScanHandlerTest::TearDown()
{
}

/**
 * @tc.name: EventScanHandlerTest001
 * @tc.desc: Test EventScanHandler with an empty scan directory
 * @tc.type: FUNC
 */
HWTEST_F(EventScanHandlerTest, EventScanHandlerTest001, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. build a scan request with an empty directory.
     * @tc.steps: step2. handle the request without a next handler.
     * @tc.expected: scan returns true when no expired file exists.
     */
    // covered chain functions: HandleRequest, Scan
    EventScanHandler scanHandler;
    auto request = std::make_shared<EventScanRequest>();
    request->moduleName = "module_a";
    request->scanDir = TEST_DIR + "empty_dir/";
    request->storedDayCnt = 1;
    ASSERT_TRUE(scanHandler.HandleRequest(request));
}

/**
 * @tc.name: EventScanHandlerTest002
 * @tc.desc: Test EventScanHandler deletes an expired file through the next handler
 * @tc.type: FUNC
 */
HWTEST_F(EventScanHandlerTest, EventScanHandlerTest002, testing::ext::TestSize.Level3)
{
    /**
     * @tc.steps: step1. create an expired HSE zip and a non-matching log file.
     * @tc.steps: step2. chain a delete handler after the scan handler.
     * @tc.expected: expired zip is deleted by the next handler, other file is kept.
     */
    // covered chain functions: HandleRequest, Scan, Delete
    ASSERT_TRUE(FileUtil::SaveStringToFile(EXPIRED_FILE, "expired content"));
    struct timeval times[2] = {{time(nullptr) - 3 * 24 * 60 * 60, 0}, {time(nullptr) - 3 * 24 * 60 * 60, 0}};
    ASSERT_EQ(utimes(EXPIRED_FILE.c_str(), times), 0);
    ASSERT_TRUE(FileUtil::SaveStringToFile(KEEP_FILE, "keep content"));

    auto deleteHandler = std::make_shared<EventDeleteHandler>();
    EventScanHandler scanHandler;
    scanHandler.SetNextHandler(deleteHandler);
    auto request = std::make_shared<EventScanRequest>();
    request->moduleName = "module_b";
    request->scanDir = TEST_DIR;
    request->storedDayCnt = 1;
    ASSERT_TRUE(scanHandler.HandleRequest(request));
    ASSERT_FALSE(FileUtil::FileExists(EXPIRED_FILE));
    ASSERT_TRUE(FileUtil::FileExists(KEEP_FILE));
}
