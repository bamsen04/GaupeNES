#include "filter.h"

Filter::Filter(bool isHighpass, double cutoffHz, double sampleRate)
{
    highPass = isHighpass;
    double rc = 1.0 / (2.0 * 3.1415 * cutoffHz);
    double dt = 1.0 / sampleRate;
    alpha = highPass ? rc / (rc + dt) : dt / (rc + dt);
}

double Filter::process(double input)
{
    double output;
    if (highPass)
        output = alpha * (previousOutput + input - previousInput);
    else 
        output = previousOutput + alpha * (input - previousOutput);
    
    previousInput = input;
    previousOutput = output;
    return output;
}
