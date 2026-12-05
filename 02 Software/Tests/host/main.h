// Host stand-in for the firmware's Core/Inc/main.h, so headers that only need the integer types
// (the LCD fonts) compile in the unit tests. Add -I"02 Software/Tests/host" when building tests.
#ifndef __MAIN_H
#define __MAIN_H
#include <stdint.h>
#endif
