#pragma once
#include <map>
#include <string>

// A value copy of a client event. Indices in KeyValues pointers are resolved
// to take-local model IDs before crossing the host/editor boundary.
struct GameTempValue {
    enum Kind { Integer, Number, Text, Rgba } kind=Integer;
    int integer=0;
    float number=0;
    std::string text;
    char color[4]={};
};
struct GameTempEvent {
    std::string name;
    std::map<std::string,GameTempValue> fields;
    int frame=0,modelId=0;
    // Fraction through (previous frame, frame], preserving sub-frame timing.
    double fraction=1.;
};
