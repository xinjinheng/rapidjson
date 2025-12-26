#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include "rapidjson/diff.h"

#include <iostream>
#include <string>

using namespace rapidjson;
using namespace std;

int main() {
    // Test 1: Simple object comparison
    cout << "=== Test 1: Simple object comparison ===" << endl;
    
    const char* sourceJson = "{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}";
    const char* targetJson = "{\"name\":\"John Doe\",\"age\":31,\"country\":\"USA\"}";
    
    Document source, target;
    source.Parse(sourceJson);
    target.Parse(targetJson);
    
    if (source.HasParseError()) {
        cout << "Source JSON parse error: " << source.GetParseError() << endl;
        return 1;
    }
    if (target.HasParseError()) {
        cout << "Target JSON parse error: " << target.GetParseError() << endl;
        return 1;
    }
    
    MemoryPoolAllocator<> allocator;
    DiffResult diffResult;
    Diff::Calculate(source, target, diffResult, allocator);
    
    cout << "Diff result: " << endl;
    StringBuffer sb;
    Writer<StringBuffer> writer(sb);
    diffResult.GetEntries().Accept(writer);
    cout << sb.GetString() << endl;
    
    // Merge the diff back to source
    Value merged = source;
    Diff::Merge(merged, diffResult, allocator);
    
    cout << "Merged result: " << endl;
    sb.Clear();
    merged.Accept(writer);
    cout << sb.GetString() << endl << endl;
    
    // Test 2: Array comparison
    cout << "=== Test 2: Array comparison ===" << endl;
    
    const char* sourceArrayJson = "{\"items\":[1,2,3]}";
    const char* targetArrayJson = "{\"items\":[2,3,4,5]}";
    
    source.Parse(sourceArrayJson);
    target.Parse(targetArrayJson);
    
    diffResult.Clear();
    Diff::Calculate(source, target, diffResult, allocator);
    
    cout << "Diff result: " << endl;
    sb.Clear();
    diffResult.GetEntries().Accept(writer);
    cout << sb.GetString() << endl;
    
    // Merge the diff back to source
    merged = source;
    Diff::Merge(merged, diffResult, allocator);
    
    cout << "Merged result: " << endl;
    sb.Clear();
    merged.Accept(writer);
    cout << sb.GetString() << endl << endl;
    
    // Test 3: Complex nested structure
    cout << "=== Test 3: Complex nested structure ===" << endl;
    
    const char* sourceComplexJson = "{\"user\":{\"name\":\"John\",\"address\":{\"city\":\"New York\",\"zip\":10001},\"hobbies\":[\"reading\",\"music\"]}}";
    const char* targetComplexJson = "{\"user\":{\"name\":\"John Doe\",\"address\":{\"city\":\"Los Angeles\",\"state\":\"CA\"},\"hobbies\":[\"reading\",\"sports\",\"travel\"],\"email\":\"john@example.com\"}}";
    
    source.Parse(sourceComplexJson);
    target.Parse(targetComplexJson);
    
    diffResult.Clear();
    Diff::Calculate(source, target, diffResult, allocator);
    
    cout << "Diff result: " << endl;
    sb.Clear();
    diffResult.GetEntries().Accept(writer);
    cout << sb.GetString() << endl;
    
    // Merge the diff back to source
    merged = source;
    Diff::Merge(merged, diffResult, allocator);
    
    cout << "Merged result: " << endl;
    sb.Clear();
    merged.Accept(writer);
    cout << sb.GetString() << endl << endl;
    
    // Test 4: Values with special characters
    cout << "=== Test 4: Values with special characters ===" << endl;
    
    const char* sourceSpecialJson = "{\"key/with/slashes\":\"value\",\"key~with~tildes\":\"value\"}";
    const char* targetSpecialJson = "{\"key/with/slashes\":\"new value\",\"another~key\":\"another value\"}";
    
    source.Parse(sourceSpecialJson);
    target.Parse(targetSpecialJson);
    
    diffResult.Clear();
    Diff::Calculate(source, target, diffResult, allocator);
    
    cout << "Diff result: " << endl;
    sb.Clear();
    diffResult.GetEntries().Accept(writer);
    cout << sb.GetString() << endl;
    
    // Merge the diff back to source
    merged = source;
    Diff::Merge(merged, diffResult, allocator);
    
    cout << "Merged result: " << endl;
    sb.Clear();
    merged.Accept(writer);
    cout << sb.GetString() << endl << endl;
    
    cout << "All tests completed!" << endl;
    return 0;
}