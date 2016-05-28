#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

// #include "stdafx.h"
// #include <conio.h>
#include <iostream>
// #include <string>
#include <windows.h>

// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"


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

void variablesDeclaration(const std::array<uint8_t, 6>  &address, unsigned short port = 851)
{
    long                  nErr, nPort; 
    char                  *pchSymbols = NULL; 
    UINT                  uiIndex; 
    AmsAddr               Addr;
    PAmsAddr              pAddr = &Addr; 
    AdsSymbolUploadInfo   tAdsSymbolUploadInfo; 
    PAdsSymbolEntry       pAdsSymbolEntry; 

    // Open communication port on the ADS router
    nPort = AdsPortOpen();
    
    // Setup the AmsAddr from parameters 
    int i = 0;
    for (auto item : address) {
        pAddr->netId.b[i++] = item;
    }
    pAddr->port = port;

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
    for (uiIndex = 0; uiIndex < 10; uiIndex++)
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


int test(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
    // DLLVersion();
    int index = 0;
    for (auto item : address) {
        std::cout << "list item " << index << ": " << std::to_string(item) << std::endl;
    }
    variablesDeclaration(address, port);
	return port;
}

namespace py = pybind11;

PYBIND11_PLUGIN(ads) {
    py::module m("ads", R"pbdoc(
        Pybind11 example plugin
        -----------------------

        .. currentmodule:: ads

        .. autosummary::
           :toctree: _generate

           test
    )pbdoc");

    m.def("DLLVersion", &DLLVersion, R"pbdoc(
        Get DLL version
         )pbdoc");
         
    m.def("variablesDeclaration", &test, R"pbdoc(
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
