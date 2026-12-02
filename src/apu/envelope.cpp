#include "envelope.h"

void Envelope::clock()
{
    if (start) {
        start = false;
        decay = 15;
        divider = period;
    } else if (divider == 0) {
        divider = period;
        if (decay > 0) 
            decay--;
        else if (loop)
            decay = 15;
    } else divider--;
}

int Envelope::getOutput()
{
    return constantVolume ? period : decay;
}
