#include "adsTools.h"

#include <iostream>

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"


void printAmsNetId(const AmsAddr &addr)
{
	std::cout << "PLC ";
	for(size_t i = 0 ; i < 6 ; i ++ ){
		std::cout << (uint8_t)addr.netId.b[i] + 0 << ".";
	}
	std::cout << ":" << addr.port << std::endl;
}

// ADS Return Code
std::string ErrorCodeToString(size_t nErr)
{
	std::string res;
	res += "Ads error " + std::to_string(nErr) + " : ";

	switch (nErr)
	{
	case	0:			res +="No Error."; break;
	case	1:			res +="Internal Error."; break;
	case	2:			res +="No Rtime."; break;
	case	3:			res +="Allocation locked memory error."; break;
	case	4:			res +="Insert mailbox error."; break;
	case	5:			res +="Wrong receive HMSG."; break;
	case	6:			res +="Target port not found."; break;
	case	7:			res +="Target machine not found."; break;
	case	8:			res +="Unknown command ID."; break;
	case	9:			res +="Bad task ID."; break;
	case	10:			res +="No IO."; break;
	case	11:			res +="Unknown AMS command."; break;
	case	12:			res +="Win 32 error."; break;
	case	13:			res +="Port is not connected."; break;
	case	14:			res +="Invalid AMS length."; break;
	case	15:			res +="Invalid AMS Net ID."; break;
	case	16:			res +="Low Installation level."; break;
	case	17:			res +="No debug available."; break;
	case	18:			res +="Port disabled."; break;
	case	19:			res +="Port is already connected."; break;
	case	20:			res +="AMS Sync Win32 error."; break;
	case	21:			res +="AMS Sync timeout."; break;
	case	22:			res +="AMS Sync AMS error"; break;
	case	23:			res +="AMS Sync no index map."; break;
	case	24:			res +="Invalid AMS port."; break;
	case	25:			res +="No memory."; break;
	case	26:			res +="TCP send error."; break;
	case	27:			res +="Host unreachable."; break;
	case	1280:		res +="Router: no locked memory."; break;
	case	1282:		res +="Router: mailbox full."; break;
	case	1792:		res +="error class <device error>"; break;
	case	1793:		res +="Service is not supported by server."; break;
	case	1794:		res +="Invalid index group."; break;
	case	1795:		res +="Invalid index offset."; break;
	case	1796:		res +="Reading/writing not permitted."; break;
	case	1797:		res +="Parameter size not correct."; break;
	case	1798:		res +="Invalid parameter value(s)."; break;
	case	1799:		res +="Device is not in a ready state."; break;
	case	1800:		res +="Device is busy."; break;
	case	1801:		res +="Invalid context (must be in Windows)."; break;
	case	1802:		res +="Out of memory."; break;
	case	1803:		res +="Invalid parameter value(s)."; break;
	case	1804:		res +="Not found (files, ...)."; break;
	case	1805:		res +="Syntax error in command or file."; break;
	case	1806:		res +="Objects do not match."; break;
	case	1807:		res +="Object already exists."; break;
	case	1808:		res +="Symbol not found."; break;
	case	1809:		res +="Symbol version is invalid."; break;
	case	1810:		res +="Server is not i a valid state."; break;
	case	1811:		res +="ADS transmode is not supported."; break;
	case	1812:		res +="Notification handle is invalid."; break;
	case	1813:		res +="Notification client not registered."; break;
	case	1814:		res +="No more notification handles."; break;
	case	1815:		res +="Size for watch to big."; break;
	case	1816:		res +="Device is not initialized."; break;
	case	1817:		res +="Device has a timeout."; break;
	case	1818:		res +="Query interface has failed."; break;
	case	1819:		res +="Wrong interface required."; break;
	case	1820:		res +="Class ID is invalid."; break;
	case	1821:		res +="Object ID is invalid."; break;
	case	1856:		res +="Error class <client error>"; break;
	case	1857:		res +="Parameter at service is invalid."; break;
	case	1858:		res +="Polling list is empty."; break;
	case	1859:		res +="Variable connection is already in use."; break;
	case	1860:		res +="Invoke ID already in use."; break;
	case	1861:		res +="Timeout has elapsed."; break;
	case	1862:		res +="Error in win32 subsystem."; break;
	case	1863:		res +="Timeout value is invalid."; break;
	case	1864:		res +="Ads port is not opened."; break;
	case	1865:		res +="No AMS addr."; break;
	case	1872:		res +="An internal in ADS sync has occured."; break;
	case	1873:		res +="Hash table overflow."; break;
	case	1874:		res +="There are no more symbols in the hash table."; break;
	case	1875:		res +="There are no more symbols in cache."; break;
	case	1876:		res +="An invalid response has been received."; break;
	case	1877:		res +="Sync port is locked."; break;

	default:
		break;
	}
	res += "\n";
	return res;
}


static unsigned int _parseDecimal(const char** pchCursor)
{
	unsigned int nVal = 0;
	char chNow;
	while (chNow = **pchCursor, chNow >= '0' && chNow <= '9')
	{
		//shift digit in
		nVal *= 10;
		nVal += chNow - '0';

		++*pchCursor;
	}
	return nVal;
}

AmsAddr parseAmsAddr(const char* pchar) {
	AmsAddr addr;
	for (size_t i = 0; i < 7; i++) {
		unsigned int nVal;
		nVal = _parseDecimal(&pchar);
		if (nVal == 0) {
			throw std::runtime_error("Bad format for AmsNetId");
		}
		if (i == 6) {
			addr.port = nVal;
		}
		else {
			addr.netId.b[i] = nVal;
			pchar++;
		}
	}
	return addr;
}