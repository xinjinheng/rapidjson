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

#ifndef RAPIDJSON_TIMEOUT_H_
#define RAPIDJSON_TIMEOUT_H_

#include "rapidjson.h"
#include "reader.h"
#include "document.h"
#include "timeoutfilereadstream.h"

RAPIDJSON_NAMESPACE_BEGIN

//! Parse JSON document from a file with timeout control
/*! \param filename File name to read from.
    \param document The document to store parsed JSON.
    \param parseFlags Combination of \ref ParseFlag.
    \param allocator Allocator for the document.
    \param timeoutMs Timeout in milliseconds. Default is 30000 (30 seconds).
    eturn Whether the parsing is successful.
*/
template <typename Encoding = UTF8<>, typename Allocator = MemoryPoolAllocator<> >
ParseResult ParseWithTimeout(const char* filename, GenericDocument<Encoding, Allocator>& document, unsigned parseFlags = kParseDefaultFlags, Allocator* allocator = 0, size_t timeoutMs = 30000) {
    FILE* fp = fopen(filename, "rb");
    if (!fp) {
        return ParseResult(kParseErrorFileAccess, 0);
    }

    char buffer[65536]; // 64KB buffer
    TimeoutFileReadStream is(fp, buffer, sizeof(buffer), timeoutMs);

    ParseResult result = document.ParseStream<parseFlags | kParseTimeoutFlag>(is, allocator);

    fclose(fp);
    return result;
}

//! Parse JSON document from a file with timeout control (using default allocator)
/*! \param filename File name to read from.
    \param document The document to store parsed JSON.
    \param parseFlags Combination of \ref ParseFlag.
    \param timeoutMs Timeout in milliseconds. Default is 30000 (30 seconds).
    eturn Whether the parsing is successful.
*/
template <typename Encoding = UTF8<> >
ParseResult ParseWithTimeout(const char* filename, GenericDocument<Encoding>& document, unsigned parseFlags = kParseDefaultFlags, size_t timeoutMs = 30000) {
    return ParseWithTimeout(filename, document, parseFlags, 0, timeoutMs);
}

RAPIDJSON_NAMESPACE_END

#endif // RAPIDJSON_TIMEOUT_H_
