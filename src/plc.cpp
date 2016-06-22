#include "plc.h"

#include <iostream>

#include "adsTools.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"


#define	PADSNEXTDATATYPEENTRY(pEntry)	(*((unsigned long*)(((char*)pEntry)+((PAdsDatatypeEntry)pEntry)->entryLength)) \
						? ((PAdsDatatypeEntry)(((char*)pEntry)+((PAdsDatatypeEntry)pEntry)->entryLength)): NULL)



// ADS state callback function
void __stdcall Callback(AmsAddr* pAddr, AdsNotificationHeader* pNotification, unsigned long hUser)
{
  int8_t       nIndex;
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

unsigned long PLC::registerCallback()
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
  nErr = AdsSyncAddDeviceNotificationReq(pAddr, ADSIGRP_DEVICE_DATA, ADSIOFFS_DEVDATA_ADSSTATE, &adsNotificationAttrib, Callback, hUser, &hNotification);
  if (nErr) std::cerr << "Error: AdsSyncAddDeviceNotificationReq: " << nErr << "\n";
  hNotifications_.push_back(hNotification);
  return hNotification;
}

unsigned long PLC::unregisterCallback(unsigned long hNotification)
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



PLC::PLC(const std::array<uint8_t, 6>  &address, unsigned short port):
		addr_(_getAmsAddr(address, port)),
		adsState_(6),
		deviceState_(0),
		lastStatusError_(0)
{
	long  	 		 nPort;
//	long			 nErr;
//	nErr = AdsSyncSetTimeout(1000);
	// Open communication port on the ADS router
	nPort = AdsPortOpen();
}


PLC::~PLC()
{
	long  	 		 nErr;

	std::cout << "PLC ";
	for( int i = 0 ; i < 6 ; i ++ ){
		std::cout << (uint8_t)addr_.netId.b[i] + 0 << ".";
	}
	std::cout << ":" << addr_.port << std::endl;
	for (unsigned long hNotification : hNotifications_) {
		std::cout << "Unregister notification : " << hNotification << std::endl;
		unregisterCallback(hNotification);
	}

	// Close communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << ErrorCodeToString(nErr) ;

	std::cout << "  connection closed.\n";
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
	AdsSymbolUploadInfo2  tAdsSymbolUploadInfo;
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
    	dataTypes_[PADSDATATYPENAME(pAdsDatatypeEntry)] = DataType(pAdsDatatypeEntry);
    	pAdsDatatypeEntry = PADSNEXTDATATYPEENTRY(pAdsDatatypeEntry);

	}

    return nErr;
}


AdsVariable PLC::createVariableFromName(std::string	name) const
{
	return AdsVariable(addr_, name);
}


AdsVariable PLC::createVariableFromIndex(std::string name, unsigned long iGroup, unsigned long	iOffs, unsigned long size) const
{
	return AdsVariable(addr_, name, iGroup, iOffs, size);
}


void PLC::test()
{

}



////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_PLC(py::module &m) {
    py::class_<PLC>(m, "PLC")
		.def(py::init<const std::array<uint8_t, 6>  &, unsigned short >())
        .def("status", [](PLC& plc) {
        py::gil_scoped_release gil; // release GIL lock
        auto res = plc.status();
        return res;						//
    }, "Wait for more messages")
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
        .def("registerCallback", &PLC::registerCallback)
        .def("unregisterCallback", &PLC::unregisterCallback)
        .def("test", &PLC::test);
}
