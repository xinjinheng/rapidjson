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

#include "rapidjson/rapidjson.h"
#include "rapidjson/document.h"
#include "rapidjson/timeoutfilereadstream.h"
#include "rapidjson/reader.h"
#include "rapidjson/timeout.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace rapidjson;

// 创建一个测试JSON文件
void CreateTestFile(const std::string& filename) {
    std::ofstream file(filename);
    file << "{" << std::endl;
    file << "  \"name\": \"RapidJSON\"," << std::endl;
    file << "  \"version\": 1.1," << std::endl;
    file << "  \"features\": [\"fast\", \"lightweight\", \"embedded\"]," << std::endl;
    file << "  \"platforms\": [\"Windows\", \"Linux\", \"macOS\"]," << std::endl;
    file << "  \"performance\": {" << std::endl;
    file << "    \"parse_speed\": \"very fast\"," << std::endl;
    file << "    \"memory_usage\": \"low\"" << std::endl;
    file << "  }" << std::endl;
    file << "}" << std::endl;
    file.close();
}

// 示例1: 使用TimeoutFileReadStream和GenericReader进行带超时的解析
void Example1(const std::string& filename) {
    std::cout << "Example 1: Using TimeoutFileReadStream with GenericReader" << std::endl;
    
    FILE* fp = fopen(filename.c_str(), "rb");
    if (!fp) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }
    
    // 创建带超时的文件读取流 (10秒超时)
    char buffer[65536]; // 64KB缓冲区
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 10000);
    
    // 创建解析器和文档
    Document document;
    Reader reader;
    
    try {
        // 解析JSON，使用kParseTimeoutFlag启用超时功能
        ParseResult result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, document);
        
        if (result) {
            std::cout << "Parsing successful!" << std::endl;
            std::cout << "Name: " << document["name"].GetString() << std::endl;
            std::cout << "Version: " << document["version"].GetDouble() << std::endl;
        } else {
            std::cerr << "Parsing failed: " << GetParseError_En(result.Code()) << " at offset " << result.Offset() << std::endl;
        }
    } catch (const ParseTimeoutException& e) {
        std::cerr << "Parsing timed out: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "An error occurred: " << e.what() << std::endl;
    }
    
    fclose(fp);
    std::cout << std::endl;
}

// 示例2: 使用便捷函数ParseWithTimeout
void Example2(const std::string& filename) {
    std::cout << "Example 2: Using ParseWithTimeout convenience function" << std::endl;
    
    Document document;
    
    try {
        // 使用便捷函数解析JSON，设置5秒超时
        ParseResult result = ParseWithTimeout(filename.c_str(), document, kParseDefaultFlags, 5000);
        
        if (result) {
            std::cout << "Parsing successful!" << std::endl;
            std::cout << "Name: " << document["name"].GetString() << std::endl;
            std::cout << "Version: " << document["version"].GetDouble() << std::endl;
            
            // 遍历features数组
            std::cout << "Features: ";
            const Value& features = document["features"];
            for (SizeType i = 0; i < features.Size(); ++i) {
                if (i > 0) std::cout << ", ";
                std::cout << features[i].GetString();
            }
            std::cout << std::endl;
        } else {
            std::cerr << "Parsing failed: " << GetParseError_En(result.Code()) << " at offset " << result.Offset() << std::endl;
        }
    } catch (const ParseTimeoutException& e) {
        std::cerr << "Parsing timed out: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "An error occurred: " << e.what() << std::endl;
    }
    
    std::cout << std::endl;
}

// 示例3: 使用带超时的SAX解析
struct MySAXHandler {
    bool startObject() { std::cout << "StartObject()" << std::endl; return true; }
    bool key(const char* str, SizeType length, bool copy) { std::cout << "Key(\"" << std::string(str, length) << "\")" << std::endl; return true; }
    bool endObject(SizeType memberCount) { std::cout << "EndObject(" << memberCount << ")" << std::endl; return true; }
    bool startArray() { std::cout << "StartArray()" << std::endl; return true; }
    bool endArray(SizeType elementCount) { std::cout << "EndArray(" << elementCount << ")" << std::endl; return true; }
    bool null() { std::cout << "Null()" << std::endl; return true; }
    bool boolean(bool b) { std::cout << "Boolean(" << (b ? "true" : "false") << ")" << std::endl; return true; }
    bool numberInteger(int i) { std::cout << "NumberInteger(" << i << ")" << std::endl; return true; }
    bool numberInteger64(int64_t i) { std::cout << "NumberInteger64(" << i << ")" << std::endl; return true; }
    bool numberUnsigned(unsigned u) { std::cout << "NumberUnsigned(" << u << ")" << std::endl; return true; }
    bool numberUnsigned64(uint64_t u) { std::cout << "NumberUnsigned64(" << u << ")" << std::endl; return true; }
    bool numberDouble(double d) { std::cout << "NumberDouble(" << d << ")" << std::endl; return true; }
    bool string(const char* str, SizeType length, bool copy) { std::cout << "String(\"" << std::string(str, length) << "\")" << std::endl; return true; }
};

void Example3(const std::string& filename) {
    std::cout << "Example 3: Using TimeoutFileReadStream with SAX parser" << std::endl;
    
    FILE* fp = fopen(filename.c_str(), "rb");
    if (!fp) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }
    
    // 创建带超时的文件读取流 (15秒超时)
    char buffer[65536];
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), 15000);
    
    // 创建SAX处理器和解析器
    MySAXHandler handler;
    Reader reader;
    
    try {
        // 使用SAX方式解析JSON
        ParseResult result = reader.Parse<kParseDefaultFlags | kParseTimeoutFlag>(is, handler);
        
        if (result) {
            std::cout << "SAX parsing successful!" << std::endl;
        } else {
            std::cerr << "SAX parsing failed: " << GetParseError_En(result.Code()) << " at offset " << result.Offset() << std::endl;
        }
    } catch (const ParseTimeoutException& e) {
        std::cerr << "SAX parsing timed out: " << e.what() << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "An error occurred: " << e.what() << std::endl;
    }
    
    fclose(fp);
    std::cout << std::endl;
}

int main() {
    const std::string testFilename = "test_timeout_parse.json";
    
    // 创建测试文件
    CreateTestFile(testFilename);
    
    // 运行示例
    Example1(testFilename);
    Example2(testFilename);
    Example3(testFilename);
    
    // 删除测试文件
    remove(testFilename.c_str());
    
    std::cout << "All examples completed." << std::endl;
    
    return 0;
}
