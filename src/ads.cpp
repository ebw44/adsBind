#include "ads.h"

#include <iostream>


void DLLVersion()
{
  long        nTemp;
  AdsVersion* pDLLVersion;

  nTemp = AdsGetDllVersion();
  pDLLVersion = (AdsVersion *)&nTemp;
  std::cout << "Version: " << (int)pDLLVersion->version << '\n';
  std::cout << "Revision: " << (int)pDLLVersion->revision << '\n';
  std::cout << "Build: " << pDLLVersion->build << '\n';
  std::cout.flush();
}

AmsAddr getAmsAddr(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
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

unsigned short status(AmsAddr addr)
{
	unsigned short   nAdsState;
	USHORT        nDeviceState;
	long  	 nErr, nPort;
	PAmsAddr   pAddr = &addr;

	// Open communication port on the ADS router
	nPort = AdsPortOpen();
	nErr = AdsSyncReadStateReq(pAddr, &nAdsState, &nDeviceState);
	if (nErr)
		std::cerr << "Error: AdsSyncReadStateReq: " << nErr << '\n';
	else
	{
		std::cout << "AdsState: " << nAdsState << '\n';
		std::cout << "DeviceState: " << nDeviceState << '\n';
	}
	std::cout.flush();

	// Close communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << "Error: AdsPortClose: " << nErr << '\n';
	return nAdsState;
}

void variablesDeclaration(AmsAddr addr)
{
    long                  nErr, nPort; 
    char                  *pchSymbols = NULL; 
    UINT                  uiIndex; 
//    AmsAddr               Addr;
    PAmsAddr              pAddr = &addr;
    AdsSymbolUploadInfo   tAdsSymbolUploadInfo; 
    PAdsSymbolEntry       pAdsSymbolEntry; 

    // Open communication port on the ADS router
    nPort = AdsPortOpen();
    
    // Read the length of the variable declaration
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO, 0x0, sizeof(tAdsSymbolUploadInfo), &tAdsSymbolUploadInfo);
    if (nErr) {
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return;
    } 
    pchSymbols = new char[tAdsSymbolUploadInfo.nSymSize]; 
    assert(pchSymbols); 

    // Read information about the PLC variables 
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, tAdsSymbolUploadInfo.nSymSize, pchSymbols); 
    if (nErr) {    
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return; 
    }
    
    // Output information about the PLC variables 
    pAdsSymbolEntry = (PAdsSymbolEntry)pchSymbols; 
    for (uiIndex = 0; uiIndex < 2; uiIndex++)
    // for (uiIndex = 0; uiIndex < tAdsSymbolUploadInfo.nSymbols; uiIndex++)
    { 
    std::cout << PADSSYMBOLNAME(pAdsSymbolEntry) << "\t\t" 
            << pAdsSymbolEntry->iGroup << '\t' 
            << pAdsSymbolEntry->iOffs << '\t' 
            << pAdsSymbolEntry->size << '\t' 
            << PADSSYMBOLTYPE(pAdsSymbolEntry) << '\t' 
            << PADSSYMBOLCOMMENT(pAdsSymbolEntry) << '\n'; 
    pAdsSymbolEntry = PADSNEXTSYMBOLENTRY(pAdsSymbolEntry);
    }
    std::cout.flush();

    // Close communication port
    nErr = AdsPortClose(); 
    if (nErr) std::cerr << "Fehler: AdsPortClose: " << nErr << '\n';

    // Release memory
    if (pchSymbols) delete(pchSymbols);
}

unsigned short status(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
	AmsAddr addr = getAmsAddr(address, port);
	return status(addr);
}

void variablesDeclaration(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
	AmsAddr addr = getAmsAddr(address, port);
	variablesDeclaration(addr);
}

int test(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
    for (auto item : address) {
        std::cout << std::to_string(item) << "." ;
    }
    std::cout << std::endl;
    AmsAddr addr = getAmsAddr(address, port);
    return status(addr);;
}


PYBIND11_PLUGIN(ads) {
    py::module m("ads", R"pbdoc(
        Pybind11 example plugin
        -----------------------

        .. currentmodule:: ads

        .. autosummary::
           :toctree: _generate

           test
    )pbdoc");

    py::class_<AdsVariable>(m, "AdsVariable")
        .def(py::init<const std::string &>())
        .def("setName", &AdsVariable::setName)
        .def("getName", &AdsVariable::getName);
        
        
    m.def("DLLVersion", &DLLVersion, R"pbdoc(
        Get DLL version
         )pbdoc");

    m.def("status",
    		(unsigned short (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &status,
    		R"pbdoc(
        Return the status of the PLC

         )pbdoc",
         py::arg("address"), py::arg("port") = 851);
         
    m.def("variablesDeclaration",
    		(void (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &variablesDeclaration,
    		R"pbdoc(
        Get the list of variable in the PLC

         )pbdoc",
         py::arg("address"), py::arg("port") = 851);     

    m.def("test", &test, R"pbdoc(
        Test function

        Some other explanation about the subtract function.
         )pbdoc",
         py::arg("address"), py::arg("port") = 851);

    return m.ptr();
}
