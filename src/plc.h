#pragma once

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// pybind11 for python binding
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;

#include "variable.h"
#include "dataType.h"


class PLC
{
public:
	PLC(const std::array<uint8_t, 6>  &address, unsigned short port);
	~PLC();

	std::tuple<unsigned short, unsigned short> status() { updateStatus();
								return std::make_tuple(adsState_, deviceState_); }
	unsigned short				adsState()			const	{ return adsState_; }
	unsigned short				deviceState()		const	{ return deviceState_; }
	long						lastErrorCode()		const	{ return lastStatusError_; }
	std::vector<AdsVariable>    variables() 				{ return variables_; }
	std::array<uint8_t, 6>      AmsNetId() 			const;
	unsigned short           	AmsPort() 			const 	{ return addr_.port; }
	py::bytes                   symbols() 			const   { return std::string(symbols_.data(), symbols_.size()); }
	py::bytes                   dataTypeChar() 		const   { return std::string(dataTypeChar_.data(), dataTypeChar_.size()); }
	const std::map<std::string, DataType> dataTypes() const { return dataTypes_; }

	long						queryVariablesDeclaration();
	AdsVariable 				PLC::createVariableFromName(std::string name) const;
	AdsVariable 				PLC::createVariableFromIndex(std::string name, unsigned long iGroup, unsigned long	iOffs, unsigned long size) const;


	void						test();
	unsigned long				registerCallback();
	unsigned long				unregisterCallback(unsigned long hNotification);

private:
	void        				updateStatus();


	AmsAddr                     	addr_;
	unsigned short                  adsState_;
	unsigned short                  deviceState_;
	long							lastStatusError_;

	std::vector<AdsVariable>  		variables_;
	std::map<std::string, DataType>      dataTypes_;
	std::vector<char>				symbols_;				// Symbols declaration
	std::vector<char>				dataTypeChar_;

	std::vector<unsigned long>		hNotifications_;

};


