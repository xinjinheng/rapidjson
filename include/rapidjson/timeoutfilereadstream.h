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
#include "error/error.h"
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <poll.h>
#endif

#ifdef __clang__
RAPIDJSON_DIAG_PUSH
RAPIDJSON_DIAG_OFF(padded)
RAPIDJSON_DIAG_OFF(unreachable-code)
RAPIDJSON_DIAG_OFF(missing-noreturn)
#endif

RAPIDJSON_NAMESPACE_BEGIN

//! Exception thrown when parsing exceeds the specified timeout
class ParseTimeoutException : public std::runtime_error {
public:
    ParseTimeoutException() : std::runtime_error("JSON parsing timed out") {}
    ParseTimeoutException(const char* message) : std::runtime_error(message) {}
};

//! File byte stream for input using fread() with timeout detection
/*!
    
ote implements Stream concept
*/
class TimeoutFileReadStream {
public:
    typedef char Ch;    //!< Character type (byte).

    //! Constructor.
    /*!
        \param fp File pointer opened for read.
        \param buffer user-supplied buffer.
        \param bufferSize size of buffer in bytes. Must >=4 bytes.
        \param timeoutMs Timeout in milliseconds. Default is 30000 (30 seconds).
    */
    TimeoutFileReadStream(std::FILE* fp, char* buffer, size_t bufferSize, size_t timeoutMs = 30000)
        : fp_(fp), buffer_(buffer), bufferSize_(bufferSize), bufferLast_(0), current_(buffer), readCount_(0), count_(0), eof_(false), timeoutMs_(timeoutMs), lastReadTime_(GetTickCount()) {
        RAPIDJSON_ASSERT(fp_ != 0);
        RAPIDJSON_ASSERT(bufferSize >= 4);
        RAPIDJSON_ASSERT(timeoutMs > 0);
#ifdef _WIN32
        fileHandle_ = (HANDLE)_get_osfhandle(_fileno(fp));
        RAPIDJSON_ASSERT(fileHandle_ != INVALID_HANDLE_VALUE);
#else
        fileDescriptor_ = fileno(fp);
        RAPIDJSON_ASSERT(fileDescriptor_ != -1);
        // Set file descriptor to non-blocking mode
        int flags = fcntl(fileDescriptor_, F_GETFL, 0);
        fcntl(fileDescriptor_, F_SETFL, flags | O_NONBLOCK);
#endif
        Read();
    }

    Ch Peek() const {
        CheckTimeout();
        return *current_;
    }

    Ch Take() {
        CheckTimeout();
        Ch c = *current_;
        Read();
        lastReadTime_ = GetTickCount();
        return c;
    }

    size_t Tell() const {
        CheckTimeout();
        return count_ + static_cast<size_t>(current_ - buffer_);
    }

    // Not implemented
    void Put(Ch) { RAPIDJSON_ASSERT(false); }
    void Flush() { RAPIDJSON_ASSERT(false); }
    Ch* PutBegin() { RAPIDJSON_ASSERT(false); return 0; }
    size_t PutEnd(Ch*) { RAPIDJSON_ASSERT(false); return 0; }

    // For encoding detection only.
    const Ch* Peek4() const {
        CheckTimeout();
        return (current_ + 4 - !eof_ <= bufferLast_) ? current_ : 0;
    }

private:
    //! Get current tick count in milliseconds
    static size_t GetTickCount() {
#ifdef _WIN32
        return ::GetTickCount();
#else
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return static_cast<size_t>(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
#endif
    }

    //! Check if timeout has occurred
    void CheckTimeout() const {
        size_t currentTime = GetTickCount();
        if (currentTime - lastReadTime_ > timeoutMs_) {
            throw ParseTimeoutException();
        }
    }

    //! Read more data from file with timeout
    void Read() {
        if (current_ < bufferLast_) {
            ++current_;
        } else if (!eof_) {
            CheckTimeout();

            size_t bytesRead = 0;
            size_t bytesToRead = bufferSize_;
            char* bufferPos = buffer_;
            size_t bytesReadTotal = 0;

            while (bytesToRead > 0) {
#ifdef _WIN32
                // Wait for data to be available
                DWORD dwBytesRead = 0;
                OVERLAPPED overlapped = {0};
                overlapped.Offset = static_cast<DWORD>(count_ + readCount_);
                overlapped.OffsetHigh = static_cast<DWORD>((count_ + readCount_) >> 32);

                if (!ReadFile(fileHandle_, bufferPos, static_cast<DWORD>(bytesToRead), &dwBytesRead, &overlapped)) {
                    DWORD error = GetLastError();
                    if (error != ERROR_IO_PENDING) {
                        throw std::runtime_error("Failed to read file");
                    }

                    // Wait for read operation to complete with timeout
                    DWORD waitResult = WaitForSingleObject(fileHandle_, static_cast<DWORD>(timeoutMs_));
                    if (waitResult == WAIT_TIMEOUT) {
                        throw ParseTimeoutException();
                    } else if (waitResult != WAIT_OBJECT_0) {
                        throw std::runtime_error("Failed to wait for file read");
                    }

                    // Get the actual number of bytes read
                    if (!GetOverlappedResult(fileHandle_, &overlapped, &dwBytesRead, FALSE)) {
                        throw std::runtime_error("Failed to get read result");
                    }
                }

                bytesRead = dwBytesRead;
#else
                // Wait for data to be available using poll
                struct pollfd fds;
                fds.fd = fileDescriptor_;
                fds.events = POLLIN;

                int pollResult = poll(&fds, 1, static_cast<int>(timeoutMs_));
                if (pollResult == -1) {
                    throw std::runtime_error("Failed to poll file descriptor");
                } else if (pollResult == 0) {
                    throw ParseTimeoutException();
                }

                // Read the data
                ssize_t readResult = read(fileDescriptor_, bufferPos, bytesToRead);
                if (readResult == -1) {
                    if (errno == EAGAIN || errno == EWOULDBLOCK) {
                        continue; // Try again
                    } else {
                        throw std::runtime_error("Failed to read file");
                    }
                }

                bytesRead = static_cast<size_t>(readResult);
#endif

                if (bytesRead == 0) {
                    break; // End of file
                }

                bytesReadTotal += bytesRead;
                bytesToRead -= bytesRead;
                bufferPos += bytesRead;
            }

            count_ += readCount_;
            readCount_ = bytesReadTotal;
            bufferLast_ = buffer_ + readCount_ - 1;
            current_ = buffer_;

            if (readCount_ < bufferSize_) {
                buffer_[readCount_] = '\0';
                ++bufferLast_;
                eof_ = true;
            }

            lastReadTime_ = GetTickCount();
        }
    }

    std::FILE* fp_;
    Ch* buffer_;
    size_t bufferSize_;
    Ch* bufferLast_;
    Ch* current_;
    size_t readCount_;
    size_t count_;  //!< Number of characters read
    bool eof_;
    size_t timeoutMs_;          //!< Timeout in milliseconds
    size_t lastReadTime_;      //!< Last successful read time in milliseconds
#ifdef _WIN32
    HANDLE fileHandle_;        //!< Windows file handle
#else
    int fileDescriptor_;       //!< POSIX file descriptor
#endif
};

RAPIDJSON_NAMESPACE_END

#ifdef __clang__
RAPIDJSON_DIAG_POP
#endif

#endif // RAPIDJSON_TIMEOUTFILEREADSTREAM_H_
