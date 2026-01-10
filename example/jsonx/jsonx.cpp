// JSON to JSONx conversion example, using SAX API.
// JSONx is an IBM standard format to represent JSON as XML.
// https://www-01.ibm.com/support/knowledgecenter/SS9H2Y_7.1.0/com.ibm.dp.doc/json_jsonx.html
// This example parses JSON text from stdin with validation, 
// and convert to JSONx format to stdout.
// Supports UTF-8, UTF-16LE, UTF-16BE, UTF-32LE, UTF-32BE encodings with automatic detection.
// Need compile with -D__STDC_FORMAT_MACROS for defining PRId64 and PRIu64 macros.

#include "rapidjson/reader.h"
#include "rapidjson/stringbuffer.h"
#include "rapidjson/filereadstream.h"
#include "rapidjson/filewritestream.h"
#include "rapidjson/encodedstream.h"
#include "rapidjson/error/en.h"
#include <cstdio>
#include <stdexcept>
#include <cstring>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

using namespace rapidjson;

struct EncodingValidationException : public std::runtime_error {
    EncodingValidationException(const char* msg, ParseErrorCode code, size_t offset, UTFType encoding)
        : std::runtime_error(msg), code_(code), offset_(offset), encoding_(encoding) {}

    ParseErrorCode code_;
    size_t offset_;
    UTFType encoding_;
};

// JSONx Writer with multi-encoding support
// Template parameters:
//   OutputStream: Output stream type (e.g., AutoUTFOutputStream, EncodedOutputStream)
//   SourceEncoding: Source encoding type for string data (default UTF8)
template <typename OutputStream, typename SourceEncoding = UTF8<>>
class JsonxWriter {
public:
    JsonxWriter(OutputStream& os, UTFType outputEncoding = kUTF8) 
        : os_(os), name_(), level_(0), hasName_(false), outputEncoding_(outputEncoding) {
    }

    bool Null() {
        return WriteStartElement("null", true);
    }
    
    bool Bool(bool b) {
        return 
            WriteStartElement("boolean") &&
            WriteString(b ? "true" : "false") &&
            WriteEndElement("boolean");
    }
    
    bool Int(int i) {
        char buffer[12];
        return WriteNumberElement(buffer, sprintf(buffer, "%d", i));
    }
    
    bool Uint(unsigned i) {
        char buffer[11];
        return WriteNumberElement(buffer, sprintf(buffer, "%u", i));
    }
    
    bool Int64(int64_t i) {
        char buffer[21];
        return WriteNumberElement(buffer, sprintf(buffer, "%" PRId64, i));
    }
    
    bool Uint64(uint64_t i) {
        char buffer[21];
        return WriteNumberElement(buffer, sprintf(buffer, "%" PRIu64, i));
    }
    
    bool Double(double d) {
        char buffer[30];
        return WriteNumberElement(buffer, sprintf(buffer, "%.17g", d));
    }

    bool RawNumber(const char* str, SizeType length, bool) {
        return
            WriteStartElement("number") &&
            WriteEscapedText(str, length) &&
            WriteEndElement("number");
    }

    bool String(const char* str, SizeType length, bool) {
        return
            WriteStartElement("string") &&
            WriteEscapedText(str, length) &&
            WriteEndElement("string");
    }

    bool StartObject() {
        return WriteStartElement("object");
    }

    bool Key(const char* str, SizeType length, bool) {
        // backup key to name_
        name_.Clear();
        for (SizeType i = 0; i < length; i++)
            name_.Put(str[i]);
        hasName_ = true;
        return true;
    }

    bool EndObject(SizeType) {
        return WriteEndElement("object");
    }

    bool StartArray() {
        return WriteStartElement("array");
    }

    bool EndArray(SizeType) {
        return WriteEndElement("array");
    }

private:
    bool WriteString(const char* s) {
        while (*s)
            os_.Put(static_cast<typename OutputStream::Ch>(*s++));
        return true;
    }

    bool WriteEscapedAttributeValue(const char* s, size_t length) {
        for (size_t i = 0; i < length; i++) {
            switch (s[i]) {
                case '&': WriteString("&amp;"); break;
                case '<': WriteString("&lt;"); break;
                case '"': WriteString("&quot;"); break;
                default: os_.Put(static_cast<typename OutputStream::Ch>(s[i])); break;
            }
        }
        return true;
    }

    bool WriteEscapedText(const char* s, size_t length) {
        for (size_t i = 0; i < length; i++) {
            switch (s[i]) {
                case '&': WriteString("&amp;"); break;
                case '<': WriteString("&lt;"); break;
                default: os_.Put(static_cast<typename OutputStream::Ch>(s[i])); break;
            }
        }
        return true;
    }

    const char* GetEncodingName() const {
        switch (outputEncoding_) {
            case kUTF8: return "UTF-8";
            case kUTF16LE: return "UTF-16";
            case kUTF16BE: return "UTF-16";
            case kUTF32LE: return "UTF-32";
            case kUTF32BE: return "UTF-32";
            default: return "UTF-8";
        }
    }

    bool WriteStartElement(const char* type, bool emptyElement = false) {
        if (level_ == 0) {
            if (!WriteString("<?xml version=\"1.0\" encoding=\"") ||
                !WriteString(GetEncodingName()) ||
                !WriteString("\"?>"))
                return false;
        }

        if (!WriteString("<json:") || !WriteString(type))
            return false;

        // For root element, need to add declarations
        if (level_ == 0) {
            if (!WriteString(
                " xsi:schemaLocation=\"http://www.datapower.com/schemas/json jsonx.xsd\""
                " xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\""
                " xmlns:json=\"http://www.ibm.com/xmlns/prod/2009/jsonx\""))
                return false;
        }

        if (hasName_) {
            hasName_ = false;
            if (!WriteString(" name=\"") ||
                !WriteEscapedAttributeValue(name_.GetString(), name_.GetSize()) ||
                !WriteString("\""))
                return false;
        }

        if (emptyElement)
            return WriteString("/>");
        else {
            level_++;
            return WriteString(">");
        }
    }

    bool WriteEndElement(const char* type) {
        if (!WriteString("</json:") ||
            !WriteString(type) ||
            !WriteString(">"))
            return false;

        // For the last end tag, flush the output stream.
        if (--level_ == 0)
            os_.Flush();

        return true;
    }

    bool WriteNumberElement(const char* buffer, int length) {
        if (!WriteStartElement("number"))
            return false;
        for (int j = 0; j < length; j++)
            os_.Put(static_cast<typename OutputStream::Ch>(buffer[j]));
        return WriteEndElement("number");
    }

    OutputStream& os_;
    StringBuffer name_;
    unsigned level_;
    bool hasName_;
    UTFType outputEncoding_;
};

int main(int argc, char* argv[]) {
    // Parse command line arguments
    bool preserveBOM = true;  // Default: preserve BOM from input
    UTFType forceOutputEncoding = kUTF8;  // Default: auto-detect from input
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--no-bom") == 0) {
            preserveBOM = false;
        } else if (strcmp(argv[i], "--utf8") == 0) {
            forceOutputEncoding = kUTF8;
        } else if (strcmp(argv[i], "--utf16le") == 0) {
            forceOutputEncoding = kUTF16LE;
        } else if (strcmp(argv[i], "--utf16be") == 0) {
            forceOutputEncoding = kUTF16BE;
        } else if (strcmp(argv[i], "--utf32le") == 0) {
            forceOutputEncoding = kUTF32LE;
        } else if (strcmp(argv[i], "--utf32be") == 0) {
            forceOutputEncoding = kUTF32BE;
        } else if (strcmp(argv[i], "--help") == 0) {
            fprintf(stderr, "Usage: %s [options]\n", argv[0]);
            fprintf(stderr, "Options:\n");
            fprintf(stderr, "  --no-bom       Do not write BOM to output\n");
            fprintf(stderr, "  --utf8         Force UTF-8 output encoding\n");
            fprintf(stderr, "  --utf16le      Force UTF-16LE output encoding\n");
            fprintf(stderr, "  --utf16be      Force UTF-16BE output encoding\n");
            fprintf(stderr, "  --utf32le      Force UTF-32LE output encoding\n");
            fprintf(stderr, "  --utf32be      Force UTF-32BE output encoding\n");
            fprintf(stderr, "  --help         Show this help message\n");
            fprintf(stderr, "\nIf no encoding option is specified, output encoding matches input encoding.\n");
            return 0;
        }
    }

#ifdef _WIN32
    // Prevent Windows converting between CR+LF and LF
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif

    // Prepare JSON reader and input stream with automatic encoding detection
    GenericReader<AutoUTF<unsigned>, UTF8<>> reader;
    char readBuffer[65536];
    FileReadStream is(stdin, readBuffer, sizeof(readBuffer));
    
    // AutoUTFInputStream automatically detects encoding from BOM or content
    AutoUTFInputStream<unsigned, FileReadStream> eis(is);
    
    // Get detected encoding information
    UTFType inputEncoding = eis.GetType();
    bool inputHasBOM = eis.HasBOM();

    // Determine output encoding (use forced encoding if specified, otherwise match input)
    UTFType outputEncoding = (forceOutputEncoding != kUTF8) ? forceOutputEncoding : inputEncoding;

    // Prepare JSON writer and output stream
    char writeBuffer[65536];
    FileWriteStream os(stdout, writeBuffer, sizeof(writeBuffer));
    
    // AutoUTFOutputStream writes output in the specified encoding
    AutoUTFOutputStream<unsigned, FileWriteStream> eos(os, outputEncoding, preserveBOM && inputHasBOM);
    
    // JsonxWriter with multi-encoding support
    JsonxWriter<AutoUTFOutputStream<unsigned, FileWriteStream>, UTF8<>> writer(eos, outputEncoding);

    // JSON reader parse from the input stream with encoding validation
    // kParseValidateEncodingFlag enables encoding validation during parsing
    if (!reader.Parse<kParseValidateEncodingFlag>(eis, writer)) {
        ParseErrorCode errorCode = reader.GetParseErrorCode();
        size_t errorOffset = reader.GetErrorOffset();
        
        // Determine encoding type name for error message
        const char* encodingName = "Unknown";
        switch (inputEncoding) {
            case kUTF8: encodingName = "UTF-8"; break;
            case kUTF16LE: encodingName = "UTF-16LE"; break;
            case kUTF16BE: encodingName = "UTF-16BE"; break;
            case kUTF32LE: encodingName = "UTF-32LE"; break;
            case kUTF32BE: encodingName = "UTF-32BE"; break;
            default: encodingName = "Unknown"; break;
        }
        
        fprintf(stderr, "\nEncoding Validation Error:\n");
        fprintf(stderr, "  Error Code: %s\n", GetParseError_En(errorCode));
        fprintf(stderr, "  Error Offset: %zu\n", errorOffset);
        fprintf(stderr, "  Input Encoding: %s\n", encodingName);
        fprintf(stderr, "  Input Has BOM: %s\n", inputHasBOM ? "Yes" : "No");
        
        // Additional error details based on error type
        if (errorCode == kParseErrorStringUnicodeEscapeInvalidHex) {
            fprintf(stderr, "  Detail: Invalid Unicode escape sequence\n");
        } else if (errorCode == kParseErrorStringUnicodeSurrogateInvalid) {
            fprintf(stderr, "  Detail: Invalid UTF-16 surrogate pair\n");
        } else if (errorCode == kParseErrorStringInvalidEncoding) {
            fprintf(stderr, "  Detail: Invalid encoding sequence detected\n");
        }
        
        return 1;
    }

    return 0;
}
