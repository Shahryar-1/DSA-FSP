#ifndef TRAFFICMIND_JSON_REQUEST_H
#define TRAFFICMIND_JSON_REQUEST_H
#include "../dsa/VehicleData.h"
#include <string>
struct VehicleCommand { VehicleType type; int source; int destination; };
// A deliberately restricted JSON schema, not a general-purpose JSON DOM.
class JsonRequest {
private:
    const std::string& input;
    std::size_t position;
    void whitespace();
    bool take(char expected);
    bool stringValue(std::string& output);
    bool integerValue(int& output);
public:
    explicit JsonRequest(const std::string& text);
    bool vehicle(VehicleCommand& command);
    bool emptyObject(); // Empty/whitespace body or {} for lifecycle commands.
};
#endif
