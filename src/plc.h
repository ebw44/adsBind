#pragma once

#define NOMINMAX
#include <windows.h>
#include <map>
#include <array>

// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// pybind11 for python binding
#ifdef PYTHON
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
namespace py = pybind11;
#endif

#include "variable.h"
#include "dataType.h"


class PLC
{
public:
	static AmsAddr getAmsAddr(int argc, char *argv[]);

	PLC(AmsAddr addr);
	PLC(const std::array<uint8_t, 6>  &address, unsigned short port);
	PLC(unsigned short port);
	~PLC();
	PLC(const PLC& that) = delete;
	PLC& operator=(const PLC& that) = delete;
	PLC(const PLC&& that) = delete;
	PLC& operator=(const PLC&& that) = delete;

	std::tuple<unsigned short, unsigned short> status() { updateStatus();
								return std::make_tuple(adsState_, deviceState_); }
	unsigned short				adsState()			const	{ return adsState_; }
	unsigned short				deviceState()		const	{ return deviceState_; }
	long						lastErrorCode()		const	{ return lastStatusError_; }
	const std::vector<AdsVariable>&    variables()  const   { return variables_; }
	AmsAddr						addr() 				const   { return addr_; }
	std::array<uint8_t, 6>      AmsNetId() 			const;
	unsigned short           	AmsPort() 			const 	{ return addr_.port; }
	const std::map<std::string, DataType> &dataTypes() const { return dataTypes_; }

	long						run() ;
	long						stop() ;
	long						queryVariablesDeclaration();
	AdsVariable 				createVariableFromName(std::string name);
	AdsVariable 				createVariableFromIndex(std::string name, unsigned long iGroup, unsigned long	iOffs, unsigned long size);

	void						test();
	static void __stdcall PLC::CallbackVariable(AmsAddr* pAddr, AdsNotificationHeader* pNotification, unsigned long hUser);
	static unsigned long				registerVariableCallback(AdsVariable *variable, AdsNotificationAttrib &adsNotificationAttrib);
	static unsigned long 				unregisterVariableCallback(uint32_t hUser, unsigned long &hNotification);
	unsigned long				registerStateCallback();
	unsigned long				unregisterStateCallback(unsigned long hNotification);

#ifdef PYTHON
	py::bytes                   symbols() 			const   { return std::string(symbols_.data(), symbols_.size()); }
	py::bytes                   dataTypeChar() 		const   { return std::string(dataTypeChar_.data(), dataTypeChar_.size()); }
#endif

private:
	static std::map<uint32_t, AdsVariable*>	varNotifications_;	 // Variable notifications map

	void        				updateStatus();


	AmsAddr                     	addr_;
	unsigned short                  adsState_;
	unsigned short                  deviceState_;
	long							lastStatusError_;

	std::vector<AdsVariable>  		variables_;
	std::map<std::string, DataType>      dataTypes_;
	std::vector<char>				symbols_;				// Symbols declaration
	std::vector<char>				dataTypeChar_;

	std::vector<unsigned long>		hNotifications_;		// list of hNotification of plc (the one of the variables are store in the variable)

};


