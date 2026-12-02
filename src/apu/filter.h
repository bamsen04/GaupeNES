#pragma once

class Filter
{
public:
    Filter(bool isHighpass, double cutoffHz, double sampleRate);
    double process(double input);
private:
    bool highPass;
    double alpha;
    double previousInput = 0.0;
    double previousOutput = 0.0;
};