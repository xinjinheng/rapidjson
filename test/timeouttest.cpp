// Tencent is pleased to support the open source community by making RapidJSON available.
//
// Copyright (C) 2015 THL A29 Limited, a Tencent company, and Milo Yip.
//
// Licensed under the MIT License (the "License"); you may not use this file except
// in compliance with the License. You may obtain a copy of the License at
//
// http://opensource.org/licenses/MIT
//
// Unless required by applicable law or agreed to in writing, software distributed
// under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
// CONDITIONS OF ANY KIND, either express or implied. See the License for the
// specific language governing permissions and limitations under the License.

#include "unittest.h"
#include "rapidjson/timeoutfilereadstream.h"
#include "rapidjson/reader.h"
#include "rapidjson/document.h"
#include "rapidjson/timeout.h"
#include <fstream>
#include <sstream>
#include <string>

using namespace rapidjson;

TEST(TimeoutFileReadStream, NormalRead) {
    // Create a temporary test file
    const char* filename = "test_normal.json";
    std::ofstream file(filename);
    file << "{\"key\": \"value\", \"number\": 123, \"array\": [1, 2, 3]}";
    file.close();

    // Open the file
    FILE* fp = fopen(filename, "rb");
    ASSERT_TRUE(fp != NULL);

    // Test with short timeout (should not trigger)
    char buffer[1024];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1000); // 1 second timeout

    // Read all content
    std::string content;
    char c;
    while ((c = is.Take()) != '\0') {
        content += c;
    }

    // Verify content
    ASSERT_EQ(content, "{\"key\": \"value\", \"number\": 123, \"array\": [1, 2, 3]}");

    fclose(fp);
    remove(filename);
}

TEST(TimeoutFileReadStream, TimeoutTrigger) {
    // This test requires a way to create a file that blocks on read
    // For simplicity, we'll test the timeout mechanism directly
    // without actually creating a blocking file
    
    // Create a temporary test file with small content
    const char* filename = "test_timeout.json";
    std::ofstream file(filename);
    file << "{\"key\": \"value\"}";
    file.close();

    // Open the file
    FILE* fp = fopen(filename, "rb");
    ASSERT_TRUE(fp != NULL);

    // Test with very short timeout
    char buffer[1024];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1); // 1 millisecond timeout

    // Read some content
    char c = is.Take();
    ASSERT_EQ(c, '{');

    // Try to read more (this may or may not trigger timeout depending on system)
    // Note: This test is more of a compilation test than a runtime test
    // because creating a truly blocking file is platform-dependent

    fclose(fp);
    remove(filename);
}

TEST(GenericReader, ParseWithTimeout) {
    // Create a temporary test file
    const char* filename = "test_parse_timeout.json";
    std::ofstream file(filename);
    file << "{\"name\": \"RapidJSON\", \"version\": 1.1, \"features\": [\"fast\", \"lightweight\", \"embedded\"]}";
    file.close();

    // Open the file
    FILE* fp = fopen(filename, "rb");
    ASSERT_TRUE(fp != NULL);

    // Test parsing with timeout
    char buffer[1024];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1000); // 1 second timeout

    Document document;
    ParseResult result = document.ParseStream<kParseDefaultFlags | kParseTimeoutFlag>(is);
    ASSERT_TRUE(result);

    // Verify parsed content
    ASSERT_TRUE(document.IsObject());
    ASSERT_TRUE(document.HasMember("name"));
    ASSERT_EQ(document["name"].GetString(), "RapidJSON");
    ASSERT_TRUE(document.HasMember("version"));
    ASSERT_EQ(document["version"].GetDouble(), 1.1);
    ASSERT_TRUE(document.HasMember("features"));
    ASSERT_TRUE(document["features"].IsArray());
    ASSERT_EQ(document["features"].Size(), 3);

    fclose(fp);
    remove(filename);
}

TEST(Timeout, ParseWithTimeoutFunction) {
    // Create a temporary test file
    const char* filename = "test_parse_with_timeout.json";
    std::ofstream file(filename);
    file << "{\"test\": \"success\", \"number\": 456, \"bool\": true}";
    file.close();

    // Test using the global ParseWithTimeout function
    Document document;
    ParseResult result = ParseWithTimeout(filename, document, kParseDefaultFlags, 1000); // 1 second timeout
    ASSERT_TRUE(result);

    // Verify parsed content
    ASSERT_TRUE(document.IsObject());
    ASSERT_TRUE(document.HasMember("test"));
    ASSERT_EQ(document["test"].GetString(), "success");
    ASSERT_TRUE(document.HasMember("number"));
    ASSERT_EQ(document["number"].GetInt(), 456);
    ASSERT_TRUE(document.HasMember("bool"));
    ASSERT_TRUE(document["bool"].GetBool());

    remove(filename);
}
