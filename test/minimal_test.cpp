#include "rapidjson/document.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/writer.h"
#include <iostream>

using namespace rapidjson;

int main() {
    // Simple JSON test
    const char* json1 = "{\"key\": \"value\", \"number\": 42}";
    const char* json2 = "{\"key\": \"value\", \"number\": 43}";

    Document doc1, doc2;
    doc1.Parse(json1);
    doc2.Parse(json2);

    if (doc1.HasParseError() || doc2.HasParseError()) {
        std::cout << "Parse error" << std::endl;
        return 1;
    }

    if (doc1["key"] == doc2["key"]) {
        std::cout << "Keys are equal" << std::endl;
    } else {
        std::cout << "Keys are not equal" << std::endl;
    }

    return 0;
}
