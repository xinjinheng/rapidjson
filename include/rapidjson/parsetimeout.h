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

#ifndef RAPIDJSON_PARSETIMEOUT_H_ 
#define RAPIDJSON_PARSETIMEOUT_H_ 

#include "reader.h"
#include "document.h"
#include "timeoutfilereadstream.h"

RAPIDJSON_NAMESPACE_BEGIN

//! Parse a JSON document from a file with timeout support.
/*! \param filename The name of the file to parse.
    \param document The document to store the parsed JSON data.
    \param parseFlags Combination of parse flags. 
    \param timeoutMs Timeout in milliseconds. Default is 30000 (30 seconds).
    \return ParseResult The result of parsing.
*/
inline ParseResult ParseFileWithTimeout(const char* filename, GenericDocument<UTF8<char>, MemoryPoolAllocator<CrtAllocator>, CrtAllocator>& document, unsigned parseFlags = kParseDefaultFlags, size_t timeoutMs = 30000) {
    std::FILE* fp = fopen(filename, "rb");
    if (!fp) {
        return ParseResult(kParseErrorUnspecificSyntaxError, 0);
    }

    // Allocate a buffer for reading the file
    const size_t bufferSize = 65536; // 64KB buffer
    char* buffer = static_cast<char*>(malloc(bufferSize));
    if (!buffer) {
        fclose(fp);
        return ParseResult(kParseErrorUnspecificSyntaxError, 0);
    }

    // Create a TimeoutFileReadStream with the specified timeout
    TimeoutFileReadStream is(fp, buffer, bufferSize, timeoutMs);

    // Parse the JSON document
    ParseResult result;
    try {
        result = document.ParseStream(is, parseFlags);
    } catch (const ParseTimeoutException&) {
        result = ParseResult(kParseErrorTermination, 0);
    }

    // Clean up
    free(buffer);
    fclose(fp);

    return result;
}

//! Parse a JSON document from a FILE* with timeout support.
/*! \param fp The FILE* to parse from.
    \param document The document to store the parsed JSON data.
    \param parseFlags Combination of parse flags. 
    \param timeoutMs Timeout in milliseconds. Default is 30000 (30 seconds).
    \return ParseResult The result of parsing.
*/
inline ParseResult ParseWithTimeout(std::FILE* fp, GenericDocument<UTF8<char>, MemoryPoolAllocator<CrtAllocator>, CrtAllocator>& document, unsigned parseFlags = kParseDefaultFlags, size_t timeoutMs = 30000) {
    if (!fp) {
        return ParseResult(kParseErrorUnspecificSyntaxError, 0);
    }

    // Allocate a buffer for reading the file
    const size_t bufferSize = 65536; // 64KB buffer
    char* buffer = static_cast<char*>(malloc(bufferSize));
    if (!buffer) {
        return ParseResult(kParseErrorUnspecificSyntaxError, 0);
    }

    // Create a TimeoutFileReadStream with the specified timeout
    TimeoutFileReadStream is(fp, buffer, bufferSize, timeoutMs);

    // Parse the JSON document
    ParseResult result;
    try {
        result = document.ParseStream(is, parseFlags);
    } catch (const ParseTimeoutException&) {
        result = ParseResult(kParseErrorTermination, 0);
    }

    // Clean up
    free(buffer);

    return result;
}

RAPIDJSON_NAMESPACE_END

#endif // RAPIDJSON_PARSETIMEOUT_H_
