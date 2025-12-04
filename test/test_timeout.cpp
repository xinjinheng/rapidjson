// Tencent is pleased to support the open source community by making RapidJSON available.
// 
// Copyright (C) 2015 THL A29 Limited, a Tencent company, and Milo Yip. All rights reserved.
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
#include "rapidjson/filereadstream.h"
#include "rapidjson/reader.h"
#include "rapidjson/document.h"

using namespace rapidjson;

// Mock handler for testing
class MockHandler {
public:
    bool Null() { return true; }
    bool Bool(bool b) { return true; }
    bool Int(int i) { return true; }
    bool Uint(unsigned u) { return true; }
    bool Int64(int64_t i) { return true; }
    bool Uint64(uint64_t u) { return true; }
    bool Double(double d) { return true; }
    bool String(const char* str, SizeType length, bool copy) { return true; }
    bool StartObject() { return true; }
    bool Key(const char* str, SizeType length, bool copy) { return true; }
    bool EndObject(SizeType memberCount) { return true; }
    bool StartArray() { return true; }
    bool EndArray(SizeType elementCount) { return true; }
};

// Test normal parsing with TimeoutFileReadStream
TEST(TimeoutFileReadStream, NormalParsing) {
    const char* json = "{\"key\": \"value\", \"number\": 42, \"array\": [1, 2, 3]}";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1000); // 1 second timeout
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler);

    ASSERT_TRUE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorNone);

    fclose(fp);
}

// Test timeout scenario with TimeoutFileReadStream
TEST(TimeoutFileReadStream, Timeout) {
    // Create a slow file stream that will cause timeout
    class SlowFileStream {
    public:
        typedef char Ch;

        SlowFileStream() : count_(0) {}

        Ch Peek() const { 
            // Simulate slow reading by sleeping
            if (count_++ < 10) {
                Sleep(200); // Sleep 200ms for each peek
                return '{';
            }
            return '\0';
        }

        Ch Take() { return Peek(); }
        size_t Tell() const { return 0; }
        void Put(Ch) {}
        void Flush() {}
        Ch* PutBegin() { return NULL; }
        size_t PutEnd(Ch*) { return 0; }

        // Add IsTimeout method to satisfy the timeout interface
        bool IsTimeout() const { 
            // Simulate timeout after 5 peeks
            return count_ > 5;
        }

    private:
        mutable int count_;
    };

    SlowFileStream is;
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler, 500); // 500ms timeout

    ASSERT_FALSE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorTimeout);
}

// Test ParseWithTimeout global function
TEST(ParseWithTimeout, NormalParsing) {
    const char* json = "[true, false, null, 123, \"test\"]";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    FileReadStream is(fp, buffer, sizeof(buffer));
    MockHandler handler;
    bool result = ParseWithTimeout(is, handler, 1000); // 1 second timeout

    ASSERT_TRUE(result);

    fclose(fp);
}

// Test TimeoutFileReadStream with very short timeout
TEST(TimeoutFileReadStream, VeryShortTimeout) {
    const char* json = "{\"long\": \"string\", \"nested\": {\"object\": {\"deep\": true}}}";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1); // 1ms timeout
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler);

    // This should complete before timeout
    ASSERT_TRUE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorNone);

    fclose(fp);
}

// Test that normal FileReadStream still works without timeout flag
TEST(TimeoutFileReadStream, WithoutTimeoutFlag) {
    const char* json = "{\"key\": \"value\"}";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1); // 1ms timeout
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags>(is, handler); // Without timeout flag

    // This should complete without checking timeout
    ASSERT_TRUE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorNone);

    fclose(fp);
}

// Test TimeoutFileReadStream with DOM parsing
TEST(TimeoutFileReadStream, DOMParsing) {
    const char* json = "{\"name\": \"RapidJSON\", \"version\": {\"major\": 1, \"minor\": 1, \"patch\": 0}}";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1000); // 1 second timeout
    Document d;
    d.ParseStream<kParseDefaultFlags | kParseTimeoutFlag>(is);

    ASSERT_FALSE(d.HasParseError());
    ASSERT_TRUE(d.IsObject());
    ASSERT_TRUE(d.HasMember("name"));
    ASSERT_TRUE(d["name"].IsString());
    ASSERT_STREQ(d["name"].GetString(), "RapidJSON");
    ASSERT_TRUE(d.HasMember("version"));
    ASSERT_TRUE(d["version"].IsObject());
    ASSERT_EQ(d["version"]["major"].GetInt(), 1);

    fclose(fp);
}

// Test IterativeParse with timeout
TEST(TimeoutFileReadStream, IterativeParse) {
    const char* json = "[1, 2, 3, 4, 5]";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 1000); // 1 second timeout
    MockHandler handler;
    Reader reader;
    reader.IterativeParseInit();

    // Parse all tokens
    while (reader.IterativeParseNext<kParseDefaultFlags | kParseTimeoutFlag>(is, handler, 1000)) {
        // Continue parsing
    }

    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorNone);

    fclose(fp);
}

// Test that timeout doesn't affect normal parsing with sufficient time
TEST(TimeoutFileReadStream, SufficientTimeout) {
    // Create a larger JSON string
    std::string largeJson = "{\"array\": [";
    for (int i = 0; i < 1000; i++) {
        largeJson += "1,";
    }
    largeJson += "0]}";

    FILE* fp = fmemopen((void*)largeJson.c_str(), largeJson.size(), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[4096];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 5000); // 5 seconds timeout
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler);

    ASSERT_TRUE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorNone);

    fclose(fp);
}

// Test TimeoutFileReadStream constructor with default timeout
TEST(TimeoutFileReadStream, DefaultTimeout) {
    const char* json = "true";
    FILE* fp = fmemopen((void*)json, strlen(json), "r");
    ASSERT_TRUE(fp != NULL);

    char buffer[64];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer)); // Default timeout (30 seconds)
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler);

    ASSERT_TRUE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorNone);

    fclose(fp);
}

// Test that timeout error code is properly set
TEST(TimeoutFileReadStream, TimeoutErrorCode) {
    // Create a stream that will timeout
    class TimeoutStream {
    public:
        typedef char Ch;

        TimeoutStream() : count_(0) {}

        Ch Peek() const { return '{'; }
        Ch Take() { return '{'; }
        size_t Tell() const { return 0; }
        void Put(Ch) {}
        void Flush() {}
        Ch* PutBegin() { return NULL; }
        size_t PutEnd(Ch*) { return 0; }

        bool IsTimeout() const { 
            // Timeout after first check
            return count_++ > 0;
        }

    private:
        mutable int count_;
    };

    TimeoutStream is;
    MockHandler handler;
    Reader reader;
    bool result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler, 100);

    ASSERT_FALSE(result);
    ASSERT_EQ(reader.GetParseResult().Code(), kParseErrorTimeout);
    ASSERT_STREQ(GetParseError_En(reader.GetParseResult().Code()), "Parsing timed out");
}

int main(int argc, char* argv[]) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}