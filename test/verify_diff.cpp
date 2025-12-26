#include <iostream>
#include <string>
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include "rapidjson/diff.h"

using namespace rapidjson;
using namespace std;

// Simple function to print JSON value
string ToString(const Value& value) {
    StringBuffer sb;
    Writer<StringBuffer> writer(sb);
    value.Accept(writer);
    return sb.GetString();
}

int main() {
    cout << "Testing JSON Diff API..." << endl;
    
    // Test data
    const char* source = "{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}";
    const char* target = "{\"name\":\"John Doe\",\"age\":31,\"country\":\"USA\"}";
    
    // Parse JSON
    Document src, tgt;
    src.Parse(source);
    tgt.Parse(target);
    
    if (src.HasParseError() || tgt.HasParseError()) {
        cout << "Parse error!" << endl;
        return 1;
    }
    
    MemoryPoolAllocator<> allocator;
    DiffResult diff;
    
    // Calculate diff
    Diff::Calculate(src, tgt, diff, allocator);
    
    cout << "Diff result: " << ToString(diff.GetEntries()) << endl;
    
    // Merge diff back
    Value merged = src;
    Diff::Merge(merged, diff, allocator);
    
    cout << "Merged: " << ToString(merged) << endl;
    cout << "Target:  " << target << endl;
    
    // Check if merged equals target
    if (ToString(merged) == target) {
        cout << "✓ Test PASSED: Merge result matches target!" << endl;
    } else {
        cout << "✗ Test FAILED: Merge result doesn't match target!" << endl;
    }
    
    return 0;
}