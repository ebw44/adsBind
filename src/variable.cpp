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

	// Read the value of a PLC-variable, via index
	nErr = AdsSyncReadReq(pAddr, indexGroup, indexOffset, dataLength, data);
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
	}
	return nErr;
}

long _writeValue(AmsAddr addr, unsigned long indexGroup, unsigned long indexOffset, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 			  pAddr = &addr;

	// Write the value of a PLC-variable, via index
	nErr = AdsSyncWriteReq(pAddr, indexGroup, indexOffset, dataLength, data);
	if (nErr) {
		std::cerr << ErrorCodeToString(nErr) ;
	}
	return nErr;
}


AdsVariable::AdsVariable(const AmsAddr &addr, const PAdsSymbolEntry pAdsSymbolEntry) :
		addr_(addr),
		name_(PADSSYMBOLNAME(pAdsSymbolEntry)),
		type_(std::string(PADSSYMBOLTYPE(pAdsSymbolEntry))),
        comment_(PADSSYMBOLCOMMENT(pAdsSymbolEntry)),
		iGroup_(pAdsSymbolEntry->iGroup),
        iOffs_(pAdsSymbolEntry->iOffs),
        size_(pAdsSymbolEntry->size),
		dataType_(pAdsSymbolEntry->dataType),
		flags_(pAdsSymbolEntry->flags)
{
	lastValueChar_.resize(size_);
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
	type_		= std::string(PADSSYMBOLTYPE(pAdsSymbolEntry));
	comment_	= PADSSYMBOLCOMMENT(pAdsSymbolEntry);
	iGroup_ 	= pAdsSymbolEntry->iGroup;
	iOffs_		= pAdsSymbolEntry->iOffs;
	size_		= pAdsSymbolEntry->size;
	dataType_	= pAdsSymbolEntry->dataType;
	flags_		= pAdsSymbolEntry->flags;
	lastValueChar_.resize(size_);
}


AdsVariable::AdsVariable(const AmsAddr &addr, std::string name,	unsigned long iGroup,
						unsigned long iOffs, unsigned long size):
		addr_(addr),
		name_(name),
//		type_(type)
//	comment_	= PADSSYMBOLCOMMENT(pAdsSymbolEntry);
		iGroup_(iGroup),
        iOffs_(iOffs),
        size_(size)
//	dataType_	= pAdsSymbolEntry->dataType;
//	flags_		= pAdsSymbolEntry->flags;
{
// TODO: initialize everything else.
	lastValueChar_.resize(size_);
}

AdsVariable::AdsVariable(const AmsAddr &addr, std::string name,	unsigned long iGroup,
						unsigned long iOffs, unsigned long size, uint32_t dataType, unsigned long flag, std::string type, std::string comment):
		addr_(addr),
		name_(name),
		type_(type),
		comment_(comment),
		iGroup_(iGroup),
        iOffs_(iOffs),
        size_(size),
		dataType_(dataType),
		flags_(flag)
{
	lastValueChar_.resize(size_);
}

void AdsVariable::updateValue()
{
	if (getValue(addr_, iGroup_, iOffs_, size_, lastValueChar_.data())) {
//	if (getValue(addr_, name_, size_, lastValueChar_.data())) {
		std::cerr << "\twhen getting the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
	lastValue_ = std::string(lastValueChar_.data(), size_);
}


py::bytes AdsVariable::valueAsByteArray()
{
	if (getValue(addr_, iGroup_, iOffs_, size_, lastValueChar_.data())) {	// use index
//	if (getValue(addr_, name_, size_, lastValueChar_.data())) {				// use name
		std::cerr << "\twhen getting the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
	lastValue_ = std::string(lastValueChar_.data(), size_);
    return lastValue_;
}

long AdsVariable::writeValue(py::bytes value)
{
	long	nErr;
	std::string data = (std::string) value;

	nErr = _writeValue(addr_, iGroup_, iOffs_, size_, (char*)data.data());
	if (nErr) {
		std::cerr << "\twhen writing the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
    return nErr;
}

std::vector<AdsVariable> AdsVariable::children(const DataType &dataType) const
{
	std::vector<AdsVariable>	res;
	for (int j = 0 ; j < dataType.nSubItems(); j++) {
		DataType child = dataType.children(j);
		auto childPostfix = child.name();
		std::string childName = name_ ;
		// Don't had a '.' if is an array index
		if (childPostfix.compare(0, 1, "[") != 0) {
			childName += '.';
		}
		childName += childPostfix;
		res.emplace_back(addr_, childName, iGroup_, iOffs_+ child.offset(), child.size(),
				child.dataType(), child.flags(), child.type(), child.comment());
//#ifndef DEBUG
//		auto adsVar = AdsVariable(addr_, childName);
//		if (adsVar.offset() != res.back().offset() ) {
//			std::cout << std::hex << iOffs_ << " / " << child.offset() << " / " << iOffs_+ child.offset()
//					<< " / " << adsVar.offset() - res.back().offset() << " / " << res.back().offset() - adsVar.offset() << std::endl;
//			std::cout << dataType.name() << " / " << dataType.type() << " / " << std::endl;
//			std::cout << "from name  ";
//			adsVar.printInfos();
//			std::cout << "from type  ";
//			res.back().printInfos();
//		}
//#endif	// DEBUG
	}
    return res;
}

void AdsVariable::printInfos() const
{
	std::cout << name_ << " / " << flags_ << " / " << type_ << " / " << size_  <<  " / "  << dataType_;
	std::cout << " / " << std::boolalpha << isReference();
	std::cout << " / " <<  std::hex << iGroup_ << " / " << iOffs_ << std::endl;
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
        .def("flags", &AdsVariable::flags)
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
        .def("writeValue", &AdsVariable::writeValue)
        .def("setType", &AdsVariable::setType)
        .def("children", &AdsVariable::children);
}

