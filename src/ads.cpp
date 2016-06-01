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


std::vector<AdsVariable> variablesDeclaration(AmsAddr addr)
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
//    std::string tempStr = std::string(pchSymbols, tAdsSymbolUploadInfo.nSymSize);
//
//    std::cout << "raw Info " << tAdsSymbolUploadInfo.nSymSize << "\n" << tempStr << std::endl;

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
    if (pchSymbols) delete(pchSymbols);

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


unsigned short status(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
	AmsAddr addr = getAmsAddr(address, port);
	return status(addr);
}

std::vector<AdsVariable> variablesDeclaration(const std::array<uint8_t, 6>  &address, unsigned short port = 851) {
	AmsAddr addr = getAmsAddr(address, port);
	return variablesDeclaration(addr);
}


py::bytes getValue(const std::array<uint8_t, 6>  &address, unsigned short port, std::string varName, unsigned long dataLength)
{
	AmsAddr addr = getAmsAddr(address, port);
	char *data = new char[dataLength+1];
	getValue(addr, varName, dataLength, data);
    return std::string(data, dataLength);
}




void test(const std::array<uint8_t, 6>  &address, unsigned short port, std::string varName) {
    AmsAddr addr = getAmsAddr(address, port);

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

std::string AdsVariable::valueAsString() const
{
	char		*data;
	if (type_.substr(0,6) == "STRING") {
		data = new char[size_];
		getValue(addr_, name_, size_, data);
		std::string		res = std::string(data);
		delete data;
		return res;
	}

	//TODO: Deal with other types.

	return std::string("");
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

// Python binding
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
        .def("name", &AdsVariable::name)
        .def("comment", &AdsVariable::comment)
        .def("type", &AdsVariable::type)
        .def("size", &AdsVariable::size)
    	.def("isPersistent", &AdsVariable::isPersistent)
//        .def("value", &AdsVariable::value)
//        .def("valueAsString", &AdsVariable::valueAsString)
//        .def("valueAsArray", &AdsVariable::valueAsArray)
        .def("valueAsByteArray", &AdsVariable::valueAsByteArray);
        
        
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
    		(std::vector<AdsVariable> (*)(const std::array<uint8_t, 6>  &address, unsigned short port)) &variablesDeclaration,
    		R"pbdoc(
        Get the list of variable in the PLC

         )pbdoc",
         py::arg("address"), py::arg("port") = 851);     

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
