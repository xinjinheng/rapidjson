# SAX 解析器网络流专用异常处理机制实现总结

## 一、实现目标
为 SAX 解析器添加网络流专用异常处理机制，实现以下功能：
1. 网络中断后可安全终止解析并释放资源
2. 支持解析状态保存与恢复，适应应对分片传输场景
3. 添加超时控制与数据校验，避免程序挂起和内存错误
4. 提供完整的错误码体系，区分网络错误与解析错误

## 二、实现内容

### 1. 网络流专用错误码体系
在 `include/rapidjson/error.h` 中添加了四个网络流专用错误码：
- `kParseErrorNetworkTimeout`：网络超时
- `kParseErrorNetworkDisconnect`：网络连接断开
- `kParseErrorNetworkDataCorruption`：网络数据损坏
- `kParseErrorNetworkBufferFull`：网络缓冲区满

### 2. 解析状态保存与恢复功能
在 `include/rapidjson/reader.h` 中添加了以下方法：
- `SaveParsingState(IterativeParsingState* state)`：保存当前解析状态
- `RestoreParsingState(IterativeParsingState state)`：恢复解析状态
- `IsStateRecoverable()`：检查当前状态是否可恢复
- `SetNetworkError(ParseErrorCode errorCode, size_t offset)`：设置网络错误
- `IsNetworkError()`：检查是否为网络错误
- `SafelyTerminateNetworkParsing(ParseErrorCode errorCode, size_t offset)`：安全终止网络解析
- `PrepareForNetworkRecovery()`：准备网络恢复
- `GetNetworkError(ParseErrorCode* errorCode, size_t* offset)`：获取网络错误信息

### 3. 网络流基类与异常类
在 `include/rapidjson/stream.h` 中添加了：
- `NetworkStreamBase`：网络流基类，提供超时控制、字节计数和校验和计算
- `NetworkStreamError`：网络流异常类，包含网络错误码

### 4. 流包装器扩展
扩展了 `GenericStreamWrapper` 以支持网络流功能，添加了以下方法：
- `SetNetworkTimeout(size_t timeout)`：设置网络超时
- `GetNetworkTimeout()`：获取网络超时
- `SetMaxBytes(size_t maxBytes)`：设置最大字节数
- `GetMaxBytes()`：获取最大字节数
- `GetCurrentBytes()`：获取当前字节数
- `GetChecksum()`：获取校验和
- `ResetNetworkStats()`：重置网络统计信息
- `IsNetworkTimeout()`：检查是否网络超时
- `IsNetworkError()`：检查是否网络错误
- `GetNetworkErrorCode()`：获取网络错误码
- `GetNetworkErrorInfo()`：获取网络错误信息

## 三、实现细节

### 1. 状态管理
将 `IterativeParsingState` 枚举从 `GenericReader` 类的私有部分移动到公共部分，以便在状态保存和恢复方法中使用。

### 2. 错误处理
通过 `IsNetworkError()` 方法区分网络错误与解析错误，网络错误码范围为 `kParseErrorNetworkTimeout` 到 `kParseErrorNetworkBufferFull`。

### 3. 恢复机制
`IsStateRecoverable()` 方法定义了六种可恢复状态：
- `IterativeParsingMemberKeyState`
- `IterativeParsingMemberValueState`
- `IterativeParsingElementState`
- `IterativeParsingKeyValueDelimiterState`
- `IterativeParsingMemberDelimiterState`
- `IterativeParsingElementDelimiterState`

## 四、构建验证
项目已成功构建，所有示例程序编译通过，未破坏现有功能。

## 五、使用示例

```cpp
// 保存解析状态
GenericReader::IterativeParsingState state;
reader.SaveParsingState(&state);

// 恢复解析状态
reader.RestoreParsingState(state);

// 检查状态是否可恢复
if (reader.IsStateRecoverable()) {
    // 准备恢复解析
    if (reader.PrepareForNetworkRecovery()) {
        // 继续解析
    }
}

// 处理网络错误
if (reader.IsNetworkError()) {
    ParseErrorCode errorCode;
    size_t offset;
    reader.GetNetworkError(&errorCode, &offset);
    // 处理错误
}
```

## 六、后续工作
1. 编写专门的测试用例验证网络流功能
2. 优化网络流的性能和稳定性
3. 完善文档和使用示例
