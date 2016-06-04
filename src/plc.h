#pragma once

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"


#include "variable.h"

class PLC
{
public:
	PLC(const std::array<uint8_t, 6>  &address, unsigned short port);
	~PLC();

	std::tuple<unsigned short, unsigned short> status() { updateStatus();
								return std::make_tuple(adsState_, deviceState_); }

	long 						getVariablesDatatype();

	void						test();

private:
	void        				updateStatus();


	AmsAddr                 	addr_;
	unsigned short              adsState_;
	unsigned short              deviceState_;

	std::vector<AdsVariable>    variables_;
	std::string 				dataType_;
};
