#include "plc.h"

#include <iostream>
#include <assert.h>

#include "adsTools.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// Some ADSSYMBOLFLAG were removed from TcAdsDef, adding the values from Beckhoff's official repository to keep compatibility
// https://github.com/Beckhoff/ADS/blob/d6b2a895330bcb6e541ee662cec091bede287d4b/AdsLib/standalone/AdsDef.h#L63
#ifndef ADSIGRP_SYM_UPLOADINFO2
#define ADSIGRP_SYM_UPLOADINFO2 0xF00F
#endif
#ifndef ADSIGRP_SYM_DT_UPLOAD
#define ADSIGRP_SYM_DT_UPLOAD 0xF00E
#endif



#define	PADSNEXTDATATYPEENTRY(pEntry)	(*((unsigned long*)(((char*)pEntry)+((PAdsDatatypeEntry)pEntry)->entryLength)) \
						? ((PAdsDatatypeEntry)(((char*)pEntry)+((PAdsDatatypeEntry)pEntry)->entryLength)): NULL)



// ADS state callback function
void __stdcall stateCallback(AmsAddr* pAddr, AdsNotificationHeader* pNotification, unsigned long hUser)
{
  short       nIndex;
  nIndex = *(short *)pNotification->data;
  switch (nIndex)
  {
  case ADSSTATE_RUN:
    std::cout << "PLC run\n";
    break;
  case ADSSTATE_STOP:
    std::cout << "PLC stop\n";
    break;
  default :
    std::cout << "PLC ADS-State" << nIndex << "\n";
    break;
  }
  std::cout.flush ();
}

// TwinCAT router callback function
void __stdcall RouterCall (long nReason)
{
  switch (nReason)
  {
  case AMSEVENT_ROUTERSTOP:
    std::cout << "TwinCAT-Router stop\n";
    break;
  case AMSEVENT_ROUTERSTART:
    std::cout << "TwinCAT-Router start\n";
    break;
  case AMSEVENT_ROUTERREMOVED:
    std::cout << "TwinCAT-Router removed\n";
    break;
  default:
    std::cout << "TwinCAT-Router AMS-Event " << nReason << "\n";
    break;
  }
  std::cout.flush ();
}

long setTimeOut(long t){
	long			 nErr;
	nErr = AdsSyncSetTimeout(t);
	return nErr;
}

AmsAddr _getAmsAddr(const std::array<uint8_t, 6>  &address, unsigned short port) {
    AmsAddr               Addr;
    PAmsAddr              pAddr = &Addr;

    // Setup the AmsAddr from parameters
    int i = 0;
    for (auto item : address) {
        pAddr->netId.b[i++] = item;
    }
    pAddr->port = port;

    return Addr;
}

uint64_t _getAmsID(const AmsAddr &addr){
	uint64_t res;
	res = *((uint64_t*) &addr);
	return res;
}


long _status(AmsAddr addr, unsigned short &adsState, unsigned short &deviceState)
{
	long  	 		 nErr;
	PAmsAddr   		 pAddr = &addr;

	nErr = AdsSyncReadStateReq(pAddr, &adsState, &deviceState);
	if (nErr)
		std::cerr << ErrorCodeToString(nErr) ;
	std::cout.flush();
	return nErr;
}

AmsAddr PLC::getAmsAddr(int argc, char * argv[])
{
	AmsAddr addr;
	for (size_t i = 0; i < 6; i++) {
		addr.netId.b[i] = 0;
	}
	addr.port = 851;
	if (argc > 1) {
		addr = parseAmsAddr(argv[1]);
	}
	return addr;
}

PLC::PLC(AmsAddr addr):
	addr_(addr),
	adsState_(6),
	deviceState_(0),
	lastStatusError_(0)
{
	long  	 		 nPort;
	// Open communication port on the ADS router
	nPort = AdsPortOpen();

	if (addr_.netId.b[0] == 0) {
		long                    nErr;
		nErr = AdsGetLocalAddress(&addr_);
		addr_.port = 851;
	}
	// TODO: Use AdsPortOpenEx(). It require to update AdsVariable to use xxxEx functions
	//	nPort = AdsPortOpenEx();
}

PLC::PLC(const std::array<uint8_t, 6>  &address, unsigned short port):
		addr_(_getAmsAddr(address, port)),
		adsState_(6),
		deviceState_(0),
		lastStatusError_(0)
{
	long  	 		 nPort;
	// Open communication port on the ADS router
	nPort = AdsPortOpen();
	// TODO: Use AdsPortOpenEx(). It require to update AdsVariable to use xxxEx functions
//	nPort = AdsPortOpenEx();
}


PLC::PLC(unsigned short port):
		adsState_(6),
		deviceState_(0),
		lastStatusError_(0)
{
	long                    nErr;
	long  	 		 nPort;
	// Open communication port on the ADS router
	nPort = AdsPortOpen();
	// TODO: Use AdsPortOpenEx(). It require to update AdsVariable to use xxxEx functions
//	nPort = AdsPortOpenEx();
	nErr = AdsGetLocalAddress(&addr_);
	addr_.port = port;
}


PLC::~PLC()
{
	long  	 		 nErr;

	printAmsNetId(addr_);
	for (unsigned long hNotification : hNotifications_) {
		std::cout << "Unregister notification : " << hNotification << std::endl;
		unregisterStateCallback(hNotification);
	}

	// Close communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << ErrorCodeToString(nErr) ;

	std::cout << "  connection closed.\n";
}

long PLC::run()
{
	long  	 		 nErr;
	unsigned short   nDeviceState = 0;
	void     		 *pData = NULL;

	nErr = AdsSyncWriteControlReq (&addr_, ADSSTATE_RUN, nDeviceState, 0, pData);
	if (nErr) std::cerr << ErrorCodeToString(nErr) ;

	return nErr;
}

long PLC::stop()
{
	long  	 		 nErr;
	unsigned short   nDeviceState = 0;
	void     		 *pData = NULL;

	nErr = AdsSyncWriteControlReq (&addr_, ADSSTATE_STOP , nDeviceState, 0, pData);
	if (nErr) std::cerr << ErrorCodeToString(nErr) ;

	return nErr;
}


void PLC::updateStatus()
{
	// Use copies of adsState_ and deviceState_, so we can read them during the call to _status
	unsigned short adsState = adsState_;
	unsigned short deviceState = deviceState_;
	lastStatusError_ = _status(addr_, adsState, deviceState);
	adsState_ = adsState;
	deviceState_ = deviceState;
}

std::array<uint8_t, 6> PLC::AmsNetId() const
{
	std::array<uint8_t, 6> res;
    for (int i = 0; i < 6; i++) {
        res[i] = addr_.netId.b[i];
    }
	return res;
}


long PLC::queryVariablesDeclaration()
{
//	assert(false);
	long                  nErr;
	PAmsAddr              pAddr = &addr_;
	AdsSymbolUploadInfo  tAdsSymbolUploadInfo;
	PAdsSymbolEntry       pAdsSymbolEntry;
	PAdsDatatypeEntry	  pAdsDatatypeEntry;

	// Read the length of the variable declaration
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO2, 0x0, sizeof(tAdsSymbolUploadInfo), &tAdsSymbolUploadInfo);
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
		return nErr;
	}
//	std::cout << "PLC contains " << tAdsSymbolUploadInfo.nSymbols  << " symbols."<< std::endl;
//	std::cout << "PLC contains " << tAdsSymbolUploadInfo.nDatatypeSize  << " nDatatypeSize."<< std::endl;

	symbols_.clear();
	symbols_.resize(tAdsSymbolUploadInfo.nSymSize);
	// Read information about the PLC variables
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, tAdsSymbolUploadInfo.nSymSize, symbols_.data());
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
		return nErr;
	}

	dataTypeChar_.clear();
	dataTypeChar_.resize(tAdsSymbolUploadInfo.nDatatypeSize);
	// Read information about the dataTypes
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_DT_UPLOAD, 0, tAdsSymbolUploadInfo.nDatatypeSize, dataTypeChar_.data());
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
		return nErr;
	}

    // create PLC variables
    pAdsSymbolEntry = (PAdsSymbolEntry)symbols_.data();
    variables_.clear();
    for (uint16_t uiIndex = 0; uiIndex < tAdsSymbolUploadInfo.nSymbols; uiIndex++)
    {
    	variables_.emplace_back(addr_, pAdsSymbolEntry);
    	pAdsSymbolEntry = PADSNEXTSYMBOLENTRY(pAdsSymbolEntry);
	}

    // create dataTypes
    pAdsDatatypeEntry = (PAdsDatatypeEntry)dataTypeChar_.data();
    dataTypes_.clear();
	for (uint16_t uiIndex = 0; uiIndex < tAdsSymbolUploadInfo.nDatatypes; uiIndex++)
	{
		dataTypes_.insert(std::map< std::string, DataType >::value_type(PADSDATATYPENAME(pAdsDatatypeEntry), DataType(pAdsDatatypeEntry)));
		pAdsDatatypeEntry = PADSNEXTDATATYPEENTRY(pAdsDatatypeEntry);
	}

	 //fix type with children of size 0
	for (auto& iter : dataTypes_) {
		//DataType dt = iter.second;
		for (size_t i = 0; i < iter.second.nSubItems(); i++) {
			DataType dtChild = iter.second.children(i);
			if (dtChild.size() == 0) {
				auto search = dataTypes_.find(dtChild.type());
				if (search != dataTypes_.end()) {
					if (iter.second.name().compare(0, 5, "ARRAY") == 0) {
						DataType dtChildCorrect = search->second;
						std::cout << "Fixing children of size 0 for '" << iter.second.name() << "'" << std::endl;
						uint32_t offset = 0;
						uint32_t size = dtChildCorrect.size();
						for (size_t j = 0; j < iter.second.nSubItems(); j++) {
							iter.second.setChildSize(j, size);
							iter.second.setChildOffset(j, offset);
							offset += size;
						}
						iter.second.setSize(offset);
						break;
					}
					if (iter.second.name().compare(0, 9, "REFERENCE") == 0) {
						std::cout << "Not fixing reference '" << dtChild.type() << "' of size 0 for '" << iter.second.name() << "'" << std::endl;
						break;
					}
					else {
						std::cout << "Cannot fix child '" << dtChild.type() << "' of size 0 for non ARRAY '" << iter.second.name() << "'" << std::endl;
						break;
					}
				}
				else {
					std::cout << "Cannot find datatype for child '" << dtChild.type() << "' of size 0 in '" << iter.second.name() << "'" << std::endl;
					break;
				}
			}
		}
	}


    return nErr;
}


AdsVariable PLC::createVariableFromName(std::string	name)
{
	AdsVariable v(addr_, name);
	return v;
}


AdsVariable PLC::createVariableFromIndex(std::string name, unsigned long iGroup, unsigned long	iOffs, unsigned long size)
{
	AdsVariable v(addr_, name, iGroup, iOffs, size);
	return v;
}


// Callback-function
void PLC::CallbackVariable(AmsAddr* pAddr, AdsNotificationHeader* pNotification, unsigned long hUser)
{

	  //std::cout << "Notification: " << pNotification->hNotification << ' ';

#ifdef DEBUG
		SYSTEMTIME              SystemTime, LocalTime;
		FILETIME                FileTime;
		LARGE_INTEGER           LargeInteger;
		TIME_ZONE_INFORMATION   TimeZoneInformation;

		// Convert the timestamp into SYSTEMTIME
		LargeInteger.QuadPart = pNotification->nTimeStamp;
		FileTime.dwLowDateTime = (DWORD)LargeInteger.LowPart;
		FileTime.dwHighDateTime = (DWORD)LargeInteger.HighPart;
		FileTimeToSystemTime(&FileTime, &SystemTime);

		// Convert the time value Zeit to local time
		GetTimeZoneInformation(&TimeZoneInformation);
		SystemTimeToTzSpecificLocalTime(&TimeZoneInformation, &SystemTime, &LocalTime);

		// print out the timestamp
		std::cout << LocalTime.wHour << ":" << LocalTime.wMinute << ":" << LocalTime.wSecond << '.' << LocalTime.wMilliseconds <<
			" den: " << LocalTime.wDay << '.' << LocalTime.wMonth << '.' << LocalTime.wYear << '\n';

		// Size of Buffers in Byte
		std::cout << "SampleSize: " << pNotification->cbSampleSize << '\n';

		// 32-Bit Variable (auch Zeiger), die beim AddNotification gesetzt wurde // (siehe main)
		std::cout << "hUser: " << hUser << '\n';

		// Print out the ADS-address of the sender
		printAmsNetId(*pAddr);
#endif

	  // callback method of AdsVariable
	  auto search = varNotifications_.find(hUser);
	  assert(search != varNotifications_.end());
	  search->second->callback(pNotification);
	  std::cout.flush();
}


unsigned long PLC::registerVariableCallback(AdsVariable *pVariable, AdsNotificationAttrib &adsNotificationAttrib){
	unsigned long   		nErr;
	uint32_t				hUser;

	// Create a number for the Variable notifications map
	if (varNotifications_.empty()) {
		hUser = 1;
	}
	else {
		hUser = varNotifications_.rbegin()->first +1;
	}
	if (pVariable->handle() != 0){	// Try to use handle
		nErr = AdsSyncAddDeviceNotificationReq(&pVariable->addr(), ADSIGRP_SYM_VALBYHND,
				pVariable->handle(), &adsNotificationAttrib, PLC::CallbackVariable, hUser, &(pVariable->hNotification()));
	}
	else {
		nErr = AdsSyncAddDeviceNotificationReq(&pVariable->addr(), pVariable->group(),
				pVariable->offset(), &adsNotificationAttrib, PLC::CallbackVariable, hUser, &(pVariable->hNotification()));
	}
	if (nErr) {
		throw std::runtime_error(ErrorCodeToString(nErr));
	}
	varNotifications_.insert( std::pair<uint32_t, AdsVariable*> (hUser, pVariable));
	pVariable->setUserHandle(hUser);
	return nErr;
}

unsigned long PLC::unregisterVariableCallback(uint32_t hUser, unsigned long &hNotification){
	unsigned long   		nErr;
	// The following calls return errors if TwinCAT is halted
	AmsAddr					addr;
	auto search = varNotifications_.find(hUser);
	assert(search != varNotifications_.end());
	addr = search->second->addr();
	nErr = AdsSyncDelDeviceNotificationReq(&addr, hNotification);
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) << '\n';
	}
	else {
		varNotifications_.erase(hUser);
		hNotification = 0;
		// NB: do we want to set hUser of variable to something.
	}
	return nErr;
}


unsigned long PLC::registerStateCallback()
{
  long                    nErr;
  unsigned long           hNotification, hUser = 0;
  PAmsAddr                pAddr = &addr_;
  AdsNotificationAttrib   adsNotificationAttrib;

  nErr = AdsAmsRegisterRouterNotification(&RouterCall);
  if (nErr) std::cerr << "Error: AdsAmsRegisterRouterNotification: " << nErr << '\n';

  // Invoke notification
  adsNotificationAttrib.cbLength       = sizeof(short);
  adsNotificationAttrib.nTransMode     = ADSTRANS_SERVERONCHA;
  adsNotificationAttrib.nMaxDelay      = 0; // report each change directly
  adsNotificationAttrib.dwChangeFilter = 0;
  nErr = AdsSyncAddDeviceNotificationReq(pAddr, ADSIGRP_DEVICE_DATA, ADSIOFFS_DEVDATA_ADSSTATE, &adsNotificationAttrib, stateCallback, hUser, &hNotification);
  if (nErr) std::cerr << "Error: AdsSyncAddDeviceNotificationReq: " << nErr << "\n";
  hNotifications_.push_back(hNotification);
  return hNotification;
}

unsigned long PLC::unregisterStateCallback(unsigned long hNotification)
{
	  long                    nErr;
	  PAmsAddr                pAddr = &addr_;

  // The following calls return errors if TwinCAT is halted
  nErr = AdsSyncDelDeviceNotificationReq(pAddr, hNotification);
  if (nErr) std::cerr << "Error: AdsSyncDelDeviceNotificationReq: " << nErr << '\n';

  nErr = AdsAmsUnRegisterRouterNotification();
  if (nErr) std::cerr << "Error: AdsAmsUnRegisterRouterNotification: " << nErr << '\n';

  return nErr;
}


void PLC::test()
{

}

// static variables
std::map<uint32_t, AdsVariable*>	PLC::varNotifications_;


#ifdef PYTHON
////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_PLC(py::module &m) {
    py::class_<PLC>(m, "PLC")
		.def(py::init<const std::array<uint8_t, 6>  &, unsigned short >())
		.def(py::init<unsigned short >())
        .def("status", [](PLC& plc) {
        py::gil_scoped_release gil; // release GIL lock
        auto res = plc.status();
        return res;						//
    }, "Wait for more messages")
        .def("run", &PLC::run)
        .def("stop", &PLC::stop)
        .def("variables", &PLC::variables)
        .def("AmsNetId", &PLC::AmsNetId)
        .def("AmsPort", &PLC::AmsPort)
        .def("adsState", &PLC::adsState)
        .def("deviceState", &PLC::deviceState)
        .def("lastErrorCode", &PLC::lastErrorCode)
        .def("symbols", &PLC::symbols)
        .def("dataTypes", &PLC::dataTypes)
        .def("queryVariablesDeclaration", &PLC::queryVariablesDeclaration)
        .def("createVariableFromName", &PLC::createVariableFromName)
        .def("createVariableFromIndex", &PLC::createVariableFromIndex)
        .def("registerStateCallback", &PLC::registerStateCallback)
        .def("unregisterStateCallback", &PLC::unregisterStateCallback)
        .def("test", &PLC::test);
    m.def("setTimeOut", &setTimeOut);
}
#endif