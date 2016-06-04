#include "plc.h"

#include <iostream>
#include <tuple>
#include <functional>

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


void _status(AmsAddr addr, unsigned short &adsState, unsigned short &deviceState)
{
	long  	 		 nErr;
	PAmsAddr   		 pAddr = &addr;

	nErr = AdsSyncReadStateReq(pAddr, &adsState, &deviceState);
	if (nErr)
		std::cerr << "Error: AdsSyncReadStateReq: " << nErr << '\n';
	else
	{
		std::cout << "AdsState: " << adsState << '\n';
		std::cout << "DeviceState: " << deviceState << '\n';
	}
	std::cout.flush();
}



PLC::PLC(const std::array<uint8_t, 6>  &address, unsigned short port):
		addr_(_getAmsAddr(address, port))
{
	long  	 		 nPort;
	// Open communication port on the ADS router
	nPort = AdsPortOpen();
}


PLC::~PLC()
{
	long  	 		 nErr;

	if ( pDatatypes )			delete pDatatypes;
	if ( ppDatatypeArray )	    delete ppDatatypeArray;

	// Close communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << "Error: AdsPortClose: " << nErr << '\n';

	std::cout << "PLC ";
	for( int i = 0 ; i < 6 ; i ++ ){
		std::cout << (uint8_t)addr_.netId.b[i] + 0 << ".";
	}
	std::cout << " connection closed.\n";
}


void PLC::updateStatus()
{
	_status(addr_, adsState_, deviceState_);
}


long PLC::getVariablesDeclaration()
{
//	assert(false);
	long                  nErr;
	PAmsAddr              pAddr = &addr_;
	AdsSymbolUploadInfo2  tAdsSymbolUploadInfo;
	PAdsSymbolEntry       pAdsSymbolEntry;

	// Read the length of the variable declaration
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO2, 0x0, sizeof(tAdsSymbolUploadInfo), &tAdsSymbolUploadInfo);
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return nErr;
	}
	std::cout << "PLC contains " << tAdsSymbolUploadInfo.nSymbols  << " symbols."<< std::endl;
	std::cout << "PLC contains " << tAdsSymbolUploadInfo.nDatatypeSize  << " nDatatypeSize."<< std::endl;

	symbols_.clear();
	symbols_.resize(tAdsSymbolUploadInfo.nSymSize);
	// Read information about the PLC variables
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, tAdsSymbolUploadInfo.nSymSize, symbols_.data());
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return nErr;
	}

	dataType_.clear();
	dataType_.resize(tAdsSymbolUploadInfo.nDatatypeSize);
	// Read information about the dataTypes
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_DT_UPLOAD, 0, tAdsSymbolUploadInfo.nDatatypeSize, dataType_.data());
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return nErr;
	}

    // create PLC variables
    pAdsSymbolEntry = (PAdsSymbolEntry)symbols_.data();
    for (uint16_t uiIndex = 0; uiIndex < tAdsSymbolUploadInfo.nSymbols; uiIndex++)
    {
    	variables_.emplace_back(addr_, pAdsSymbolEntry);
    	pAdsSymbolEntry = PADSNEXTSYMBOLENTRY(pAdsSymbolEntry);
	}

    return nErr;
}


void _printSubItems(PAdsDatatypeEntry p, size_t level){
	for (int j = 1 ; j < p->subItems; j++) {
		for (int i =0 ; i < level ; i++) std::cout << "  ";
		std::cout << PADSDATATYPENAME(AdsDatatypeStructItem(p, j)) << AdsDatatypeStructItem(p, j)->subItems << std::endl;
		if (AdsDatatypeStructItem(p, j)->subItems > 0) {
			_printSubItems(AdsDatatypeStructItem(p, j), level+1);
		}
	}

}

void PLC::test()
{

	std::cout << "test" << std::endl;

	size_t	nDTSize = dataType_.size();
	pDatatypes = new BYTE[nDTSize+sizeof(ULONG)];
	if ( pDatatypes )
	{
		if ( nDTSize ) {
			memcpy(pDatatypes, dataType_.data(), nDTSize);
		} else {
			return;
		}

		*(PULONG)&pDatatypes[nDTSize] = 0;
		nDatatypes = 0;
		UINT offs = 0;
		while (*(PULONG)&pDatatypes[offs])
		{
			nDatatypes++;
			offs += *(PULONG)&pDatatypes[offs];
		}
		assert(offs==nDTSize);
		ppDatatypeArray = new PAdsDatatypeEntry[nDatatypes];
		nDatatypes = offs = 0;
		while (*(PULONG)&pDatatypes[offs])
		{
			ppDatatypeArray[nDatatypes++] = (PAdsDatatypeEntry)&pDatatypes[offs];
			offs += *(PULONG)&pDatatypes[offs];
		}
		assert(offs==nDTSize);
	}

	for (int i =0 ; i < nDatatypes; i++){
			std::cout << PADSDATATYPENAME(ppDatatypeArray[i])
				<< ppDatatypeArray[i]->subItems << std::endl;
		if (ppDatatypeArray[i]->subItems > 0) {
			_printSubItems(ppDatatypeArray[i], 1);
		}
	}
	std::cout << "\n";

	std::cout << "test Done" << std::endl;
}



////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_PLC(py::module &m) {
    py::class_<PLC>(m, "PLC")
		.def(py::init<const std::array<uint8_t, 6>  &, unsigned short >())
        .def("status", &PLC::status)
        .def("variables", &PLC::variables)
        .def("symbols", &PLC::symbols)
        .def("dataType", &PLC::dataType)
        .def("getVariablesDeclaration", &PLC::getVariablesDeclaration)
        .def("test", &PLC::test);
}
