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

#include "rapidjson/document.h"
#include "rapidjson/diff.h"
#include "rapidjson/pointer.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

using namespace rapidjson;

TEST(Diff, Basic) {
    const char* sourceJSON = "{\"name\": \"test\", \"value\": 123, \"array\": [1, 2, 3]}";
    const char* targetJSON = "{\"name\": \"test\", \"value\": 456, \"array\": [1, 3, 4]}";
    
    Document source, target;
    source.Parse(sourceJSON);
    target.Parse(targetJSON);
    
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    Diff::Calculate(source, target, diff, allocator);
    
    // Check entries
    EXPECT_GT(diff.GetEntries().Size(), 0U);
    
    // Check first entry is replace value
    const Value& entries = diff.GetEntries();
    const Value& firstEntry = entries[0];
    EXPECT_EQ(firstEntry["op"].GetInt(), kDiffReplace);
    EXPECT_STREQ(firstEntry["path"].GetString(), "/value");
    EXPECT_EQ(firstEntry["value"].GetInt(), 456);
}

TEST(Diff, Add) {
    const char* sourceJSON = "{\"name\": \"test\"}";
    const char* targetJSON = "{\"name\": \"test\", \"value\": 123}";
    
    Document source, target;
    source.Parse(sourceJSON);
    target.Parse(targetJSON);
    
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    Diff::Calculate(source, target, diff, allocator);
    
    // Check entries
    EXPECT_EQ(diff.GetEntries().Size(), 1U);
    
    const Value& entries = diff.GetEntries();
    const Value& firstEntry = entries[0];
    EXPECT_EQ(firstEntry["op"].GetInt(), kDiffAdd);
    EXPECT_STREQ(firstEntry["path"].GetString(), "/value");
    EXPECT_EQ(firstEntry["value"].GetInt(), 123);
}

TEST(Diff, Remove) {
    const char* sourceJSON = "{\"name\": \"test\", \"value\": 123}";
    const char* targetJSON = "{\"name\": \"test\"}";
    
    Document source, target;
    source.Parse(sourceJSON);
    target.Parse(targetJSON);
    
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    Diff::Calculate(source, target, diff, allocator);
    
    // Check entries
    EXPECT_EQ(diff.GetEntries().Size(), 1U);
    
    const Value& entries = diff.GetEntries();
    const Value& firstEntry = entries[0];
    EXPECT_EQ(firstEntry["op"].GetInt(), kDiffRemove);
    EXPECT_STREQ(firstEntry["path"].GetString(), "/value");
}

TEST(Merge, Basic) {
    const char* sourceJSON = "{\"name\": \"test\", \"value\": 123}";
    const char* targetJSON = "{\"name\": \"test\", \"value\": 456}";
    
    Document source, target;
    source.Parse(sourceJSON);
    target.Parse(targetJSON);
    
    // Calculate diff
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    Diff::Calculate(source, target, diff, allocator);
    
    // Apply diff
    Diff::Merge(source, diff, allocator);
    
    // Check result
    EXPECT_EQ(source["value"].GetInt(), 456);
}

TEST(Diff, ArrayIndex) {
    const char* sourceJSON = "[1, 2, 3, 4, 5]";
    const char* targetJSON = "[1, 2, 6, 4, 5, 7]";
    
    Document source, target;
    source.Parse(sourceJSON);
    target.Parse(targetJSON);
    
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    Diff::Calculate(source, target, diff, allocator);
    
    // Check entries
    EXPECT_GT(diff.GetEntries().Size(), 0U);
}

TEST(Diff, ObjectDeep) {
    const char* sourceJSON = "{\"outer\": {\"inner\": {\"value\": 123}}}";
    const char* targetJSON = "{\"outer\": {\"inner\": {\"value\": 456}}}";
    
    Document source, target;
    source.Parse(sourceJSON);
    target.Parse(targetJSON);
    
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    Diff::Calculate(source, target, diff, allocator);
    
    // Check entries
    EXPECT_EQ(diff.GetEntries().Size(), 1U);
    
    const Value& entries = diff.GetEntries();
    const Value& firstEntry = entries[0];
    EXPECT_EQ(firstEntry["op"].GetInt(), kDiffReplace);
    EXPECT_STREQ(firstEntry["path"].GetString(), "/outer/inner/value");
    EXPECT_EQ(firstEntry["value"].GetInt(), 456);
}