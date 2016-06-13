#include "variable.h"

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

#include <pybind11/stl.h>
#include "adsTools.h"


long getValue(AmsAddr addr, std::string szVar, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 			  pAddr = &addr;
	unsigned long int     lHdlVar;

	// Get the handle of the PLC-variable
	nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_HNDBYNAME, 0x0, sizeof(lHdlVar), &lHdlVar, (unsigned long) szVar.size(), &(szVar.front()));
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
		return nErr;
	}

	// Read the value of a PLC-variable, via handle
	nErr = AdsSyncReadReq( pAddr, ADSIGRP_SYM_VALBYHND, lHdlVar, dataLength, data );
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
		return nErr;
	}

	// Release the handle of the PLC-variable
	nErr = AdsSyncWriteReq(pAddr, ADSIGRP_SYM_RELEASEHND, 0, sizeof(lHdlVar), &lHdlVar);
	if (nErr) std::cerr << ErrorCodeToString(nErr);

	return nErr;
}

long getValue(AmsAddr addr, unsigned long indexGroup, unsigned long indexOffset, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 			  pAddr = &addr;

	// Read the value of a PLC-variable, via handle
	nErr = AdsSyncReadReq(pAddr, indexGroup, indexOffset, dataLength, data);
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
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
		addr_(addr)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 		      pAddr = &addr_;
	char			  	  buffer[0xFFFF];

	nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_INFOBYNAMEEX, 0x0, sizeof(buffer), buffer, (unsigned long) name.size(), &(name.front()));
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
	}
	PAdsSymbolEntry pAdsSymbolEntry = (PAdsSymbolEntry)buffer;
	name_       = PADSSYMBOLNAME(pAdsSymbolEntry);
	iGroup_ 	= pAdsSymbolEntry->iGroup;
	iOffs_		= pAdsSymbolEntry->iOffs;
	size_		= pAdsSymbolEntry->size;
	type_		= std::string(PADSSYMBOLTYPE(pAdsSymbolEntry));
	flags_		= pAdsSymbolEntry->flags;
	comment_	= PADSSYMBOLCOMMENT(pAdsSymbolEntry);
	dataType_	= pAdsSymbolEntry->dataType;
}


AdsVariable::AdsVariable(const AmsAddr &addr, std::string name,	unsigned long iGroup, unsigned long	iOffs, unsigned long size):
		addr_(addr),
		name_(name),
		iGroup_(iGroup),
        iOffs_(iOffs),
        size_(size)
{
// TODO: initialize everything else.
}

void AdsVariable::updateValue()
{
	char *data = new char[size_+1];
	if (getValue(addr_, iGroup_, iOffs_, size_, data)) {
//	if (getValue(addr_, name_, size_, data)) {
		std::cerr << "\twhen getting the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
	lastValue_ = std::string(data, size_);
}


py::bytes AdsVariable::valueAsByteArray()
{
	char *data = new char[size_+1];
	if (getValue(addr_, iGroup_, iOffs_, size_, data)) {
//	if (getValue(addr_, name_, size_, data)) {
		std::cerr << "\twhen getting the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
	lastValue_ = std::string(data, size_);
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
//		auto dt = dataType.children(j).type();
//		if (dt.compare(0, 9, "REFERENCE") == 0) {
//			std::cout << childName << " / " << "X" << " / " << dt
//					<< "  / / " << res.back().type() << " / " << res.back().size() ;
//			std::cout << " / " <<  std::hex << res.back().group() << " / " << res.back().offset()
//							<< std::endl;
//		}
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
        .def("dataType", &AdsVariable::dataType)
        .def("size", &AdsVariable::size)
        .def("group", &AdsVariable::group)
        .def("offset", &AdsVariable::offset)
    	.def("isPersistent", &AdsVariable::isPersistent)
    	.def("isReference", &AdsVariable::isReference)
    	.def("isReadOnly", &AdsVariable::isReadOnly)
        .def("updateValue", [](AdsVariable& variable)
        		{
    				std::cout << "updateValue\n";
					py::gil_scoped_release gil; // release GIL lock
    				std::cout << "Gil released\n";
					variable.updateValue();
    				std::cout << "Update finish\n";

        		} )
        .def("lastValueAsByteArray", &AdsVariable::lastValueAsByteArray)
        .def("valueAsByteArray", &AdsVariable::valueAsByteArray)
        .def("children", &AdsVariable::children);
}

