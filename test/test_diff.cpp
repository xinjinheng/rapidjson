#include <iostream>
#include <string>
#include "rapidjson/document.h"
#include "rapidjson/diff.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"

using namespace rapidjson;

int main() {
    // Test 1: Simple object comparison
    const char* sourceJson = "{\"a\":1,\"b\":2,\"c\":3}";
    const char* targetJson = "{\"a\":1,\"b\":20,\"d\":4}";
    
    Document source;
    source.Parse(sourceJson);
    
    Document target;
    target.Parse(targetJson);
    
    Document diff;
    diff.SetArray();
    
    MemoryPoolAllocator<> allocator;
    DiffOptions options;
    Diff::Calculate(source, target, diff, allocator, options);
    
    StringBuffer sb;
    Writer<StringBuffer> writer(sb);
    diff.Accept(writer);
    
    std::cout << "Test 1 - Diff result: " << sb.GetString() << std::endl;
    
    // Test 2: Merge diff
    Document merged = source;
    MergeOptions mergeOptions;
    Diff::Merge(merged, diff, allocator, mergeOptions);
    
    StringBuffer sb2;
    Writer<StringBuffer> writer2(sb2);
    merged.Accept(writer2);
    
    std::cout << "Test 2 - Merged result: " << sb2.GetString() << std::endl;
    
    // Test 3: String comparison with ignoreWhitespace option
    const char* sourceJson2 = "{\"text\":\"hello   world\"}";
    const char* targetJson2 = "{\"text\":\"hello world\"}";
    
    Document source2;
    source2.Parse(sourceJson2);
    
    Document target2;
    target2.Parse(targetJson2);
    
    Document diff2;
    diff2.SetArray();
    
    DiffOptions options2;
    options2.ignoreWhitespace = true;
    Diff::Calculate(source2, target2, diff2, allocator, options2);
    
    StringBuffer sb3;
    Writer<StringBuffer> writer3(sb3);
    diff2.Accept(writer3);
    
    std::cout << "Test 3 - Diff with ignoreWhitespace: " << sb3.GetString() << std::endl;
    
    // Test 4: Complex nested structure
    const char* sourceJson3 = "{\"obj\":{\"a\":1,\"b\":2},\"arr\":[1,2,3]}";
    const char* targetJson3 = "{\"obj\":{\"a\":10,\"c\":3},\"arr\":[1,20,3,4]}";
    
    Document source3;
    source3.Parse(sourceJson3);
    
    Document target3;
    target3.Parse(targetJson3);
    
    Document diff3;
    diff3.SetArray();
    
    Diff::Calculate(source3, target3, diff3, allocator, options);
    
    StringBuffer sb4;
    Writer<StringBuffer> writer4(sb4);
    diff3.Accept(writer4);
    
    std::cout << "Test 4 - Complex diff: " << sb4.GetString() << std::endl;
    
    return 0;
}