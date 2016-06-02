#include "ads.h"

#include <iostream>
#include <iomanip>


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


unsigned short _status(AmsAddr addr)
{
	unsigned short   nAdsState;
	unsigned short   nDeviceState;
	long  	 		 nErr, nPort;
	PAmsAddr   		 pAddr = &addr;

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


py::bytes _variablesDeclarationAsByteArray(AmsAddr addr)
{
	long                  nErr, nPort;
	char                  *pchSymbols = NULL;
	PAmsAddr              pAddr = &addr;
	AdsSymbolUploadInfo   tAdsSymbolUploadInfo;
	std::string			  res;

	// Open communication port on the ADS router
	nPort = AdsPortOpen();

	// Read the length of the variable declaration
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO, 0x0, sizeof(tAdsSymbolUploadInfo), &tAdsSymbolUploadInfo);
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return res;
	}
	pchSymbols = new char[tAdsSymbolUploadInfo.nSymSize];
	assert(pchSymbols);

    // Read information about the PLC variables
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, tAdsSymbolUploadInfo.nSymSize, pchSymbols);
    if (nErr) {
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return res;
    }

	res = std::string(pchSymbols, tAdsSymbolUploadInfo.nSymSize);

	// Close communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << "Fehler: AdsPortClose: " << nErr << '\n';

	// Release memory
	if (pchSymbols) delete pchSymbols;

    return res;
}



std::vector<AdsVariable> _variablesDeclaration(AmsAddr addr)
{
    long                  nErr, nPort;
    char                  *pchSymbols = NULL;
    uint16_t              uiIndex;
    PAmsAddr              pAddr = &addr;
    AdsSymbolUploadInfo   tAdsSymbolUploadInfo;
    PAdsSymbolEntry       pAdsSymbolEntry;
    std::vector<AdsVariable>  	res;

    // Open communication port on the ADS router
    nPort = AdsPortOpen();

    // Read the length of the variable declaration
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO, 0x0, sizeof(tAdsSymbolUploadInfo), &tAdsSymbolUploadInfo);
    if (nErr) {
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return res;
    }
    pchSymbols = new char[tAdsSymbolUploadInfo.nSymSize];
    assert(pchSymbols);

    // Read information about the PLC variables
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, tAdsSymbolUploadInfo.nSymSize, pchSymbols);
    if (nErr) {
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return res;
    }

    // Output information about the PLC variables
    res.reserve(tAdsSymbolUploadInfo.nSymbols);
    pAdsSymbolEntry = (PAdsSymbolEntry)pchSymbols;
    for (uiIndex = 0; uiIndex < tAdsSymbolUploadInfo.nSymbols; uiIndex++)
    {
    	res.emplace_back(addr, pAdsSymbolEntry);
    pAdsSymbolEntry = PADSNEXTSYMBOLENTRY(pAdsSymbolEntry);
	}

    // Close communication port
    nErr = AdsPortClose();
    if (nErr) std::cerr << "Fehler: AdsPortClose: " << nErr << '\n';

    // Release memory
    if (pchSymbols) delete pchSymbols;

    return res;
}


std::vector<AdsVariable> _variablesDeclaration2(AmsAddr addr)
{
    long                  nErr, nPort; 
    char                  *pchSymbols = NULL; 
    uint16_t              uiIndex;
    PAmsAddr              pAddr = &addr;
    AdsSymbolUploadInfo   tAdsSymbolUploadInfo; 
    PAdsSymbolEntry       pAdsSymbolEntry; 
    std::vector<AdsVariable>  	res;

    // Open communication port on the ADS router
    nPort = AdsPortOpen();
    
    // Read the length of the variable declaration
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO, 0x0, sizeof(tAdsSymbolUploadInfo), &tAdsSymbolUploadInfo);
    if (nErr) {
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return res;
    } 
    pchSymbols = new char[tAdsSymbolUploadInfo.nSymSize]; 
    assert(pchSymbols); 

    // Read the length of the variable declaration
	AdsSymbolUploadInfo2 info;
	nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOADINFO2, 0, sizeof(info), &info);
	if ( nErr == ADSERR_NOERR )
	{
		char *pSym = new char[info.nSymSize];
		if ( pSym )
		{
			nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, info.nSymSize, pSym);
			if ( nErr == ADSERR_NOERR )
			{
				char *pDT = new char[info.nDatatypeSize];
				if ( pDT )
				{
					nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_DT_UPLOAD, 0, info.nDatatypeSize, pDT);
					if ( nErr == ADSERR_NOERR )
					{
						std::cout << "info.nDatatypeSize :" << info.nDatatypeSize << std::endl;
//						m_pDynSymbols = new CAdsParseSymbols(pSym, info.nSymSize, pDT, info.nDatatypeSize);
//						if ( m_pDynSymbols == NULL )
//							nErr = ADSERR_DEVICE_NOMEMORY;
					}
					delete pDT;
				}
			}
			delete pSym;
		}
	}


    // Read information about the PLC variables 
    nErr = AdsSyncReadReq(pAddr, ADSIGRP_SYM_UPLOAD, 0, tAdsSymbolUploadInfo.nSymSize, pchSymbols); 
    if (nErr) {    
        std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
        return res;
    }

    // Output information about the PLC variables
    res.reserve(tAdsSymbolUploadInfo.nSymbols);
    pAdsSymbolEntry = (PAdsSymbolEntry)pchSymbols;
    for (uiIndex = 0; uiIndex < tAdsSymbolUploadInfo.nSymbols; uiIndex++)
    {
    	res.emplace_back(addr, pAdsSymbolEntry);
    pAdsSymbolEntry = PADSNEXTSYMBOLENTRY(pAdsSymbolEntry);
	}

    // Close communication port
    nErr = AdsPortClose(); 
    if (nErr) std::cerr << "Fehler: AdsPortClose: " << nErr << '\n';

    // Release memory
    if (pchSymbols) delete pchSymbols;

    return res;
}


void getValue(AmsAddr addr, std::string szVar, unsigned long dataLength, void* data)
{
	long    			  nErr, nPort;
	PAmsAddr 			  pAddr = &addr;
	unsigned long int     lHdlVar;

	// Open communication port on the ADS router
	nPort = AdsPortOpen();

	// Get the handle of the PLC-variable
	nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_HNDBYNAME, 0x0, sizeof(lHdlVar), &lHdlVar, (unsigned long) szVar.size(), &(szVar.front()));
	if (nErr) {
		std::cerr << "Error: AdsSyncReadWriteReq: " << nErr << '\n';
		return;
	}

	// Read the value of a PLC-variable, via handle
	nErr = AdsSyncReadReq( pAddr, ADSIGRP_SYM_VALBYHND, lHdlVar, dataLength, data );
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return;
	}

	// Release the handle of the PLC-variable
	nErr = AdsSyncWriteReq(pAddr, ADSIGRP_SYM_RELEASEHND, 0, sizeof(lHdlVar), &lHdlVar);
	if (nErr) std::cerr << "Error: AdsSyncWriteReq: " << nErr << '\n';

	// Close the communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << "Error: AdsPortClose: " << nErr << '\n';
}


unsigned short status(const std::array<uint8_t, 6>  &address, unsigned short port) {
	AmsAddr addr = _getAmsAddr(address, port);
	return _status(addr);
}

std::vector<AdsVariable> variablesDeclaration(const std::array<uint8_t, 6>  &address, unsigned short port) {
	AmsAddr addr = _getAmsAddr(address, port);
	return _variablesDeclaration(addr);
}

std::vector<AdsVariable> variablesDeclaration2(const std::array<uint8_t, 6>  &address, unsigned short port) {
	AmsAddr addr = _getAmsAddr(address, port);
	return _variablesDeclaration2(addr);
}


py::bytes getValue(const std::array<uint8_t, 6>  &address, unsigned short port, std::string varName, unsigned long dataLength)
{
	AmsAddr addr = _getAmsAddr(address, port);
	char *data = new char[dataLength+1];
	getValue(addr, varName, dataLength, data);
	std::string res = std::string(data, dataLength);
	delete data;
    return res;
}


py::bytes variablesDeclarationAsByteArray(const std::array<uint8_t, 6>  &address, unsigned short port) {
	AmsAddr addr = _getAmsAddr(address, port);
	return _variablesDeclarationAsByteArray(addr);
}

void test(const std::array<uint8_t, 6>  &address, unsigned short port, std::string varName) {
    AmsAddr addr = _getAmsAddr(address, port);

}


AdsVariable::AdsVariable(const AmsAddr &addr, const PAdsSymbolEntry pAdsSymbolEntry) :
		addr_(addr),
		name_(PADSSYMBOLNAME(pAdsSymbolEntry)),
		iGroup_(pAdsSymbolEntry->iGroup),
        iOffs_(pAdsSymbolEntry->iOffs),
        size_(pAdsSymbolEntry->size),
		type_(std::string(PADSSYMBOLTYPE(pAdsSymbolEntry))),
		flags_(pAdsSymbolEntry->flags),
        comment_(PADSSYMBOLCOMMENT(pAdsSymbolEntry))
{
//	TODO: Initialize dataType_
//	std::cout << name_ << '\t' << PADSSYMBOLTYPE(pAdsSymbolEntry) << std::endl;
	adsSymbolEntry_ = *pAdsSymbolEntry;
}



py::bytes AdsVariable::valueAsByteArray() const
{
	char *data = new char[size_+1];
	getValue(addr_, name_, size_, data);
    return std::string(data, size_);
}

double AdsVariable::value() const
{
	double res = 0.0;

	if (type_ == "REAL") {
		float data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "LREAL") {
		double data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "BOOL") {
		bool data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "SINT") {
		int8_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "INT") {
		int16_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "DINT") {
		int32_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "LINT") {
		int64_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "USINT" || type_ == "BYTE") {
		uint8_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "UINT" || type_ == "WORD") {
		uint16_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "UDINT" || type_ == "DWORD") {
		uint32_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_ == "ULINT") {
		uint64_t data;
		assert(size_ == sizeof(data));
		getValue(addr_, name_, size_, &data);
		res = double(data);
	} else if (type_.substr(0,6) == "STRING") {
		std::cout << "Cannot get value of STRING" << std::endl;
		res = 0.0;
	} else if (type_ == "TIME") {
		std::cout << "Cannot get value of TIME" << std::endl;
		res = 0.0;
	} else if (type_.substr(0,5) == "ARRAY") {
		std::cout << "Cannot get value of ARRAY" << std::endl;
		res = 0.0;
	} else {
		std::cout << "Type '" << type_ << "' for '" << name_ << "' of size "  << size_ << " cannot get value." << std::endl;
		res = 0.0;
	}

	return res;
}

std::vector<double> AdsVariable::valueAsArray() const
{
	std::vector<double> res;
	if (type_.substr(0,5) == "ARRAY") {
		void *data = new char[size_];
		std::cout << "Type '" << type_ << " ,  size "  << size_ << std::endl;
		getValue(addr_, name_, size_, data);
		delete data;
	}
	res.push_back(0.0);
	return res;
}

//py::bytes AdsVariable::adsSymbolEntry() const
//{
//	return std::string(adsSymbolEntry_, adsSymbolEntry_.entryLength);
//}

void AdsVariable::test()
{
//	std::string res = std::string(adsSymbolEntry_, adsSymbolEntry_.entryLength);
	std::cout << sizeof(adsSymbolEntry_) << "," << adsSymbolEntry_.entryLength << std::endl;
}

// Python binding
PYBIND11_PLUGIN(ads) {
    py::module m("ads", R"pbdoc(
        Python binding for Twincat ads dll
        -----------------------

        .. currentmodule:: ads

        .. autosummary::
           :toctree: _generate

    )pbdoc");

    py::class_<AdsVariable>(m, "AdsVariable")
        .def(py::init<const std::string &>())
        .def("name", &AdsVariable::name)
        .def("comment", &AdsVariable::comment)
        .def("type", &AdsVariable::type)
        .def("size", &AdsVariable::size)
    	.def("isPersistent", &AdsVariable::isPersistent)
//        .def("value", &AdsVariable::value)
//        .def("valueAsArray", &AdsVariable::valueAsArray)
        .def("test", &AdsVariable::test)
        .def("valueAsByteArray", &AdsVariable::valueAsByteArray);
//        .def("adsSymbolEntry", &AdsVariable::adsSymbolEntry);
        
        
    m.def("DLLVersion", &DLLVersion, R"pbdoc(
        Get DLL version
         )pbdoc");

    m.def("status",
    		(unsigned short (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &status,
    		R"pbdoc(
        Return the status of the PLC

         )pbdoc",
         py::arg("address"), py::arg("port"));
         
    m.def("variablesDeclaration",
    		(std::vector<AdsVariable> (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &variablesDeclaration,
    		R"pbdoc(
        Get the list of variable in the PLC

         )pbdoc",
         py::arg("address"), py::arg("port"));

    m.def("variablesDeclaration2",
    		(std::vector<AdsVariable> (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &variablesDeclaration2,
    		R"pbdoc(
        Get the list of variable in the PLC

         )pbdoc",
         py::arg("address"), py::arg("port"));

    m.def("variablesDeclarationAsByteArray",
    		(py::bytes (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &variablesDeclarationAsByteArray,
    		R"pbdoc(
        Get the variable declaration from the PLC 

         )pbdoc",
         py::arg("address"), py::arg("port"));

    m.def("getValue",
    		(py::bytes (*)(const std::array<uint8_t, 6>  &address, unsigned short port, std::string varName, unsigned long dataLength)
    		)&getValue, R"pbdoc(
        get the value of a variable as bytes

         )pbdoc",
         py::arg("address"), py::arg("port"), py::arg("varName"), py::arg("dataLenght"));

    m.def("test", &test, R"pbdoc(
        Test function

        Some other explanation about the subtract function.
         )pbdoc",
         py::arg("address"), py::arg("port"), py::arg("varName"));

    return m.ptr();
}
