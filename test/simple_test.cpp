#include <iostream>
#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include "rapidjson/diff.h"

using namespace rapidjson;

int main() {
    // Source JSON - simple format to avoid parsing errors
    const char* sourceJson = "{\"name\": \"John\",\"age\": 30,\"city\": \"New York\",\"hobbies\": [\"reading\", \"music\"],\"address\": {\"street\": \"123 Main St\", \"zipcode\": \"10001\"}}";

    // Target JSON - simple format to avoid parsing errors
    const char* targetJson = "{\"name\": \"John Doe\",\"age\": 31,\"city\": \"Los Angeles\",\"hobbies\": [\"reading\", \"music\", \"sports\"],\"address\": {\"street\": \"456 Oak Ave\", \"zipcode\": \"90001\"},\"phone\": \"555-1234\"}";

    // Parse JSON
    Document source;
    source.Parse(sourceJson);
    Document target;
    target.Parse(targetJson);

    // Check for parse errors
    if (source.HasParseError() || target.HasParseError()) {
        std::cerr << "JSON parse error" << std::endl;
        return 1;
    }

    // Calculate diff
    DiffResult diff;
    GenericAllocator<> allocator;
    DiffOptions options;
    Diff::Calculate(source, target, diff, allocator, options);

    // Print diff
    StringBuffer buffer;
    Writer<StringBuffer> writer(buffer);
    diff.GetEntries().Accept(writer);
    std::cout << "Diff result: " << buffer.GetString() << std::endl;

    // Merge diff
    Document merged = source;
    MergeOptions mergeOptions;
    Diff::Merge(merged, diff, allocator, mergeOptions);

    // Print merged result
    StringBuffer mergedBuffer;
    Writer<StringBuffer> mergedWriter(mergedBuffer);
    merged.Accept(mergedWriter);
    std::cout << "Merged result: " << mergedBuffer.GetString() << std::endl;

    return 0;
}