#include "variable.h"

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

#include <pybind11/stl.h>


long getValue(AmsAddr addr, std::string szVar, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 			  pAddr = &addr;
	unsigned long int     lHdlVar;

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

	return nErr;
}

long getValue(AmsAddr addr, unsigned long indexGroup, unsigned long indexOffset, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 			  pAddr = &addr;

	// Read the value of a PLC-variable, via handle
	nErr = AdsSyncReadReq(pAddr, indexGroup, indexOffset, dataLength, data);
	if (nErr) {
		std::cerr << "Error: AdsSyncReadReq: " << nErr << '\n';
		return nErr;
	}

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
        comment_(PADSSYMBOLCOMMENT(pAdsSymbolEntry)),
		dataType_(pAdsSymbolEntry->dataType)
{
//	std::cout << name_ << '\t' << PADSSYMBOLTYPE(pAdsSymbolEntry) << std::endl;
}


AdsVariable::AdsVariable(const AmsAddr &addr, std::string name) :
		addr_(addr),
		name_(name)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 		      pAddr = &addr_;
	char			  	  buffer[0xFFFF];

	nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_INFOBYNAMEEX, 0x0, sizeof(buffer), buffer, (unsigned long) name.size(), &(name.front()));
	if (nErr) {
		std::cerr << "Error: AdsSyncReadWriteReq: " << nErr << '\n';
	}
	PAdsSymbolEntry pAdsSymbolEntry = (PAdsSymbolEntry)buffer;
	iGroup_ 	= pAdsSymbolEntry->iGroup;
	iOffs_		= pAdsSymbolEntry->iOffs;
	size_		= pAdsSymbolEntry->size;
	type_		= std::string(PADSSYMBOLTYPE(pAdsSymbolEntry));
	flags_		= pAdsSymbolEntry->flags;
	comment_	= PADSSYMBOLCOMMENT(pAdsSymbolEntry);
	dataType_	= pAdsSymbolEntry->dataType;
}

py::bytes AdsVariable::valueAsByteArray() const
{
	char *data = new char[size_+1];
	if (getValue(addr_, iGroup_, iOffs_, size_, data)) {
//	if (getValue(addr_, name_, size_, data)) {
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
		res.emplace_back(addr_, childName);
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

