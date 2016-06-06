#include "variable.h"

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

#include <pybind11/stl.h>


long getValue(AmsAddr addr, std::string szVar, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR, nPort;
	PAmsAddr 			  pAddr = &addr;
	unsigned long int     lHdlVar;

	// Open communication port on the ADS router
	nPort = AdsPortOpen();

	// Get the handle of the PLC-variable
	nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_HNDBYNAME, 0x0, sizeof(lHdlVar), &lHdlVar, (unsigned long) szVar.size(), &(szVar.front()));
	if (nErr) {
		std::cerr << "Error: AdsSyncReadWriteReq: " << nErr << '\n';
		return nErr;
	}

	// Read the value of a PLC-variable, via handle
	nErr = AdsSyncReadReq( pAddr, ADSIGRP_SYM_VALBYHND, lHdlVar, dataLength, data );
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return nErr;
	}

	// Release the handle of the PLC-variable
	nErr = AdsSyncWriteReq(pAddr, ADSIGRP_SYM_RELEASEHND, 0, sizeof(lHdlVar), &lHdlVar);
	if (nErr) std::cerr << "Error: AdsSyncWriteReq: " << nErr << '\n';

	// Close the communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << "Error: AdsPortClose: " << nErr << '\n';

	return nErr;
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


AdsVariable::AdsVariable(const AmsAddr &addr, const std::string name, const DataType &dataType) :
		addr_(addr),
		name_(name),
		type_(dataType.type()),
		size_(dataType.size())
{
//	TODO: Initialize dataType_
//	std::cout << name_ << '\t' << type_ << std::endl;
}

py::bytes AdsVariable::valueAsByteArray() const
{
	char *data = new char[size_+1];
	if (getValue(addr_, name_, size_, data)) {
		std::cerr << "\twhen getting the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
    return std::string(data, size_);
}


std::vector<AdsVariable> AdsVariable::children(const DataType &dataType) const
{
	std::vector<AdsVariable>	res;
	for (int j = 0 ; j < dataType.nSubItems(); j++) {
		auto childPostfix = dataType.children(j).name();
		std::string childName = name_ ;
		// Don't had a '.' if is an array index
		if (childPostfix.compare(0, 1, "[") != 0) {
			childName += '.';
		}
		childName += childPostfix;
		res.emplace_back(addr_, childName, dataType.children(j));
	}
    return res;
}



////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_variable(py::module &m) {
    py::class_<AdsVariable>(m, "AdsVariable")
//        .def(py::init<const std::string &>())
        .def("name", &AdsVariable::name)
        .def("comment", &AdsVariable::comment)
        .def("type", &AdsVariable::type)
        .def("size", &AdsVariable::size)
    	.def("isPersistent", &AdsVariable::isPersistent)
        .def("valueAsByteArray", &AdsVariable::valueAsByteArray)
        .def("children", &AdsVariable::children);
}

