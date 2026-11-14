#include "JsonRequest.h"
#include <climits>
JsonRequest::JsonRequest(const std::string& text) : input(text), position(0) {}
void JsonRequest::whitespace() {
    while (position < input.size() && (input[position] == ' ' || input[position] == '\t'
        || input[position] == '\r' || input[position] == '\n')) { ++position; }
}
bool JsonRequest::take(char expected) {
    whitespace();
    if (position == input.size() || input[position] != expected) { return false; }
    ++position; return true;
}
bool JsonRequest::stringValue(std::string& output) {
    if (!take('"')) { return false; }
    output.clear();
    while (position < input.size()) {
        unsigned char c = static_cast<unsigned char>(input[position++]);
        if (c == '"') { return true; }
        if (c < 32 || c >= 128) { return false; } // All schema names/types are ASCII.
        if (c == '\\') {
            if (position == input.size()) { return false; }
            char escaped = input[position++];
            switch (escaped) {
                case '"': c = '"'; break;
                case '\\': c = '\\'; break;
                case '/': c = '/'; break;
                case 'b': c = '\b'; break;
                case 'f': c = '\f'; break;
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                case 'u': {
                    unsigned value = 0;
                    for (int i = 0; i < 4; ++i) {
                        if (position == input.size()) { return false; }
                        char digit = input[position++];
                        int part = digit >= '0' && digit <= '9' ? digit - '0'
                            : digit >= 'a' && digit <= 'f' ? digit - 'a' + 10
                            : digit >= 'A' && digit <= 'F' ? digit - 'A' + 10 : -1;
                        if (part < 0) { return false; }
                        value = value * 16 + static_cast<unsigned>(part);
                    }
                    if (value >= 128) { return false; }
                    c = static_cast<unsigned char>(value); break;
                }
                default: return false;
            }
        }
        output += static_cast<char>(c);
    }
    return false;
}
bool JsonRequest::integerValue(int& output) {
    whitespace();
    bool negative = position < input.size() && input[position] == '-';
    if (negative) { ++position; }
    if (position == input.size() || input[position] < '0' || input[position] > '9') { return false; }
    std::size_t start = position;
    long long value = 0;
    const long long limit = negative ? static_cast<long long>(INT_MAX) + 1 : INT_MAX;
    while (position < input.size() && input[position] >= '0' && input[position] <= '9') {
        int digit = input[position++] - '0';
        if (value > (limit - digit) / 10) { return false; }
        value = value * 10 + digit;
    }
    if (position - start > 1 && input[start] == '0') { return false; }
    output = static_cast<int>(negative ? -value : value);
    return true;
}
bool JsonRequest::vehicle(VehicleCommand& command) {
    if (!take('{')) { return false; }
    bool seenType = false, seenSource = false, seenDestination = false;
    VehicleCommand candidate = {NORMAL, 0, 0};
    for (int field = 0; field < 3; ++field) {
        if (field && !take(',')) { return false; }
        std::string key;
        if (!stringValue(key) || !take(':')) { return false; }
        if (key == "type" && !seenType) {
            std::string value;
            if (!stringValue(value)) { return false; }
            if (value == "NORMAL") { candidate.type = NORMAL; }
            else if (value == "AMBULANCE") { candidate.type = AMBULANCE; }
            else if (value == "FIRE_TRUCK") { candidate.type = FIRE_TRUCK; }
            else { return false; }
            seenType = true;
        } else if (key == "source" && !seenSource) {
            if (!integerValue(candidate.source)) { return false; } seenSource = true;
        } else if (key == "destination" && !seenDestination) {
            if (!integerValue(candidate.destination)) { return false; } seenDestination = true;
        } else { return false; }
    }
    if (!take('}')) { return false; }
    whitespace();
    if (position != input.size() || !seenType || !seenSource || !seenDestination) { return false; }
    command = candidate; return true;
}
bool JsonRequest::emptyObject() {
    whitespace();
    if (position == input.size()) { return true; }
    if (!take('{') || !take('}')) { return false; }
    whitespace(); return position == input.size();
}
