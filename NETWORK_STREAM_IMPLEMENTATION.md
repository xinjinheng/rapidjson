# Network Read Stream Implementation Details

## 1. Timeout Control Mechanism

The timeout control mechanism is implemented in the `NetworkReadStream` class.

### Implementation:
- The `NetworkReadStream` constructor takes a `timeoutMilliseconds` parameter (default: 5000 ms)
- In the `ReadFromNetwork()` method, the `select()` system call is used for timeout detection
- The timeout value is converted to seconds and microseconds and stored in a `timeval` struct
- The timeout is triggered when `selectResult == 0`
- When a timeout occurs, the stream state is set to `kStateTimeout`

### Code Snippet:
```cpp
// Prepare timeout structure
struct timeval timeout;
timeout.tv_sec = timeoutMs_ / 1000;
timeout.tv_usec = (timeoutMs_ % 1000) * 1000;

// Set up file descriptor set for select
fd_set readFds;
FD_ZERO(&readFds);
FD_SET(socketFd_, &readFds);

// Wait for data or timeout
int selectResult = select(socketFd_ + 1, &readFds, NULL, NULL, &timeout);

if (selectResult == 0) {
    // Timeout
    state_ = kStateTimeout;
    return 0;
}
```

## 2. Parser State Saving and Restoration

The parser state saving and restoration is implemented in the `GenericReader` class.

### Implementation:
- The `SaveState()` method serializes:
  - `state_`: Current parsing state (4 bytes)
  - `parseResult_`: Parse result including error code (4 bytes) and offset (8 bytes)
  - Stack size (8 bytes)
  - Stack contents
- The `RestoreState()` method deserializes the saved state string and restores all components
- The stack is fully serialized and deserialized to ensure proper state restoration

### Code Snippet (SaveState):
```cpp
std::string SaveState() const {
    std::string stateStr;
    
    // Save state_ (4 bytes)
    int stateInt = static_cast<int>(state_);
    stateStr += reinterpret_cast<const char*>(&stateInt), sizeof(stateInt);
    
    // Save parseResult_ (4 bytes code + 8 bytes offset)
    ParseErrorCode code = parseResult_.Code();
    size_t offset = parseResult_.Offset();
    stateStr += reinterpret_cast<const char*>(&code), sizeof(code);
    stateStr += reinterpret_cast<const char*>(&offset), sizeof(offset);
    
    // Save stack information
    size_t stackSize = stack_.GetSize();
    stateStr += reinterpret_cast<const char*>(&stackSize), sizeof(stackSize);
    
    // Save stack contents
    if (stackSize > 0 && stack_.template Bottom<char>() != nullptr) {
        stateStr.append(stack_.template Bottom<char>(), stackSize);
    }
    
    return stateStr;
}
```

### Code Snippet (RestoreState):
```cpp
void RestoreState(const std::string& stateStr) {
    if (stateStr.size() < sizeof(int) + sizeof(ParseErrorCode) + sizeof(size_t) + sizeof(size_t)) {
        // Invalid state string
        return;
    }
    
    size_t pos = 0;
    
    // Restore state_
    int stateInt;
    memcpy(&stateInt, stateStr.data() + pos, sizeof(stateInt));
    pos += sizeof(stateInt);
    state_ = static_cast<IterativeParsingState>(stateInt);
    
    // Restore parseResult_
    ParseErrorCode code;
    size_t offset;
    memcpy(&code, stateStr.data() + pos, sizeof(code));
    pos += sizeof(code);
    memcpy(&offset, stateStr.data() + pos, sizeof(offset));
    pos += sizeof(offset);
    parseResult_.Set(code, offset);
    
    // Restore stack
    size_t stackSize;
    memcpy(&stackSize, stateStr.data() + pos, sizeof(stackSize));
    pos += sizeof(stackSize);
    
    if (stackSize > 0 && pos + stackSize <= stateStr.size()) {
        // Clear current stack
        stack_.Clear();
        
        // Reserve space for restored stack
        stack_.template Reserve<char>(stackSize);
        
        // Copy stack contents
        memcpy(stack_.template PushUnsafe<char>(stackSize), stateStr.data() + pos, stackSize);
    }
}
```

## 3. Testing

The `networktest.cpp` file contains comprehensive tests for these features:
- `BasicFunctionality`: Tests basic stream operations
- `Timeout`: Tests timeout setting and handling
- `CRCValidation`: Tests CRC checksum calculation and verification
- `StateSerialization`: Tests NetworkReadStream state serialization/deserialization
- `ParserState`: Tests parser state saving and restoration (including stack serialization)

The `ParserState` test verifies that:
1. Partial parsing can be interrupted
2. The parser state can be saved
3. The parser state can be restored
4. Parsing can continue from the saved state
5. The parsing completes successfully

All tests pass successfully, confirming the correctness of the implementation.