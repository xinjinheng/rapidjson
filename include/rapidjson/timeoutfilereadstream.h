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

#ifndef RAPIDJSON_TIMEOUTFILEREADSTREAM_H_ 
#define RAPIDJSON_TIMEOUTFILEREADSTREAM_H_ 

#include "filereadstream.h"
#include "error/parsetimeoutexception.h"

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#else
#include <sys/poll.h>
#include <fcntl.h>
#include <unistd.h>
#endif

RAPIDJSON_NAMESPACE_BEGIN

//! File byte stream for input using fread() with timeout support.
/*! 
ote implements Stream concept
    \see FileReadStream
*/
class TimeoutFileReadStream : public FileReadStream {
public:
    typedef char Ch;    //!< Character type (byte).

    //! Constructor.
    /*! \param fp File pointer opened for read.
        \param buffer user-supplied buffer.
        \param bufferSize size of buffer in bytes. Must >=4 bytes.
        \param timeoutMs Timeout in milliseconds. Default is 30000 (30 seconds).
    */
    TimeoutFileReadStream(std::FILE* fp, char* buffer, size_t bufferSize, size_t timeoutMs = 30000) 
        : FileReadStream(fp, buffer, bufferSize), timeoutMs_(timeoutMs) {
        RAPIDJSON_ASSERT(fp != 0);
        RAPIDJSON_ASSERT(bufferSize >= 4);

#if defined(_WIN32) || defined(_WIN64)
        // Get file handle from FILE* on Windows
        fileHandle_ = (HANDLE)_get_osfhandle(_fileno(fp));
        RAPIDJSON_ASSERT(fileHandle_ != INVALID_HANDLE_VALUE);
#else
        // Get file descriptor from FILE* on Unix-like systems
        fileDescriptor_ = fileno(fp);
        RAPIDJSON_ASSERT(fileDescriptor_ != -1);
#endif
    }

    Ch Peek() const {
        // Peek doesn't actually read from the file, so no timeout check needed
        return FileReadStream::Peek();
    }

    Ch Take() {
        // Take may trigger a Read() if the buffer is exhausted, which will check for timeout
        return FileReadStream::Take();
    }

    size_t Tell() const {
        return FileReadStream::Tell();
    }

    // For encoding detection only.
    const Ch* Peek4() const {
        return FileReadStream::Peek4();
    }

private:
    void Read() {
        if (current_ < bufferLast_) {
            ++current_;
        } else if (!eof_) {
            // Check if there is data available to read before calling fread()
            if (!IsDataAvailable()) {
                throw ParseTimeoutException("Parsing timed out");
            }

            count_ += readCount_;
            readCount_ = std::fread(buffer_, 1, bufferSize_, fp_);
            bufferLast_ = buffer_ + readCount_ - 1;
            current_ = buffer_;

            if (readCount_ < bufferSize_) {
                buffer_[readCount_] = '\0';
                ++bufferLast_;
                eof_ = true;
            }
        }
    }

    bool IsDataAvailable() {
#if defined(_WIN32) || defined(_WIN64)
        // Check if data is available on Windows using WaitForSingleObject
        // Note: WaitForSingleObject returns when the file handle is signaled,
        // which can indicate data availability or other events
        DWORD result = WaitForSingleObject(fileHandle_, static_cast<DWORD>(timeoutMs_));
        if (result == WAIT_TIMEOUT) {
            return false;
        } else if (result == WAIT_FAILED) {
            // An error occurred, treat it as data not available
            return false;
        } else {
            // Data is available
            return true;
        }
#else
        // Check if data is available on Unix-like systems using poll
        struct pollfd pfd;
        pfd.fd = fileDescriptor_;
        pfd.events = POLLIN; // Check for data to read

        int result = poll(&pfd, 1, static_cast<int>(timeoutMs_));
        if (result == 0) {
            // Timeout occurred - no data available within the specified time
            return false;
        } else if (result < 0) {
            // An error occurred, treat it as data not available
            return false;
        } else {
            // Data is available for reading
            return true;
        }
#endif
    }

    size_t timeoutMs_;  //!< Timeout in milliseconds

#if defined(_WIN32) || defined(_WIN64)
    HANDLE fileHandle_;  //!< File handle for Windows
#else
    int fileDescriptor_;  //!< File descriptor for Unix-like systems
#endif

    // Friend declaration to access private members from FileReadStream
    friend class FileReadStream;
};

RAPIDJSON_NAMESPACE_END

#endif // RAPIDJSON_TIMEOUTFILEREADSTREAM_H_
