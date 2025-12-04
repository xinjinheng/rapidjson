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

#ifndef RAPIDJSON_PARSETIMEOUTEXCEPTION_H_ 
#define RAPIDJSON_PARSETIMEOUTEXCEPTION_H_ 

#include "error.h"
#include <exception>

RAPIDJSON_NAMESPACE_BEGIN

//! Exception thrown when parsing exceeds a specified time limit.
/*! \ingroup RAPIDJSON_ERRORS
    \see TimeoutFileReadStream, GenericReader::Parse
*/
class ParseTimeoutException : public std::exception {
public:
    ParseTimeoutException() : std::exception() {}
    ParseTimeoutException(const char* message) : std::exception(message) {}
    ParseTimeoutException(const std::string& message) : std::exception(message.c_str()) {}
};

RAPIDJSON_NAMESPACE_END

#endif // RAPIDJSON_PARSETIMEOUTEXCEPTION_H_
