#pragma once

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

// pybind11 for python binding
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;

#include "variable.h"

class PLC
{
public:
	PLC(const std::array<uint8_t, 6>  &address, unsigned short port);
	~PLC();

	std::tuple<unsigned short, unsigned short> status() { updateStatus();
								return std::make_tuple(adsState_, deviceState_); }
	std::vector<AdsVariable>    variables() 		{ return variables_; }
//	const std::vector<char>     symbols() const     { return symbols_; }
	py::bytes                   symbols() const     { return std::string(symbols_.data(), symbols_.size()); }
	py::bytes                   dataType() const     { return std::string(dataType_.data(), dataType_.size()); }


	long						getVariablesDeclaration();

	void						test();

private:
	void        				updateStatus();


	AmsAddr                 	addr_;
	unsigned short              adsState_;
	unsigned short              deviceState_;

	std::vector<AdsVariable>    variables_;
	std::vector<char>			symbols_;				// Symbols declaration
	std::vector<char>			dataType_;

	unsigned char				   *pDatatypes;
	size_t							nDatatypes;
	PPAdsDatatypeEntry				ppDatatypeArray;
};
