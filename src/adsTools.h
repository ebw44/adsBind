#pragma once

#include <string>

// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"


void printAmsNetId(const AmsAddr &addr);
// ADS Return Code
std::string ErrorCodeToString(size_t nErr);
