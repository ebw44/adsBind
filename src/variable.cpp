#include "variable.h"
#include <assert.h>
#include <algorithm>

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

#ifdef PYTHON
#include <pybind11/stl.h>
#include <pybind11/functional.h>
#endif

#include <iostream>
#include <mutex>
#include "adsTools.h"

#include "plc.h"


std::mutex				valueMutex_;		// mutex to for lastValue...

long getValue(AmsAddr addr, std::string szVar, unsigned long dataLength, void* data)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 			  pAddr = &addr;
	unsigned long	      lHdlVar;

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

AdsVariable::AdsVariable():
	addr_(AmsAddr()),
	name_(""),
	type_(""),
	comment_(""),
	iGroup_(0),
	iOffs_(0),
	size_(0),
	dataType_(0),
	flags_(0),
	handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
	hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
	hUser_(std::numeric_limits<unsigned long>::quiet_NaN()),
	lastCallbackTimeStamp_(0)
{
	//std::cout << "AdsVariable default constructor" << std::endl;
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
		flags_(pAdsSymbolEntry->flags),
		handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hUser_(std::numeric_limits<unsigned long>::quiet_NaN()),
		lastCallbackTimeStamp_(0)
{
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
}


AdsVariable::AdsVariable(const AmsAddr &addr, std::string name) :
		addr_(addr),
		handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
		lastCallbackTimeStamp_(0)
{
	long    			  nErr = ADSERR_NOERR;
	PAmsAddr 		      pAddr = &addr_;
	char			  	  buffer[0xFFFF];

	nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_INFOBYNAMEEX, 0x0, sizeof(buffer), buffer, (unsigned long) name.size(), &(name.front()));
	if (nErr) {
		// TODO: convert to custom exception when https://github.com/pybind/pybind11/issues/246 is available
		throw std::runtime_error(ErrorCodeToString(nErr));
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
	valueCharBeforeLastCallback_.resize(size_);
}


AdsVariable::AdsVariable(const AmsAddr &addr, std::string name,	unsigned long iGroup,
						unsigned long iOffs, unsigned long size):
		addr_(addr),
		name_(name),
//		type_(type)
//	comment_	= PADSSYMBOLCOMMENT(pAdsSymbolEntry);
		iGroup_(iGroup),
        iOffs_(iOffs),
        size_(size),
//	dataType_	= pAdsSymbolEntry->dataType;
//	flags_		= pAdsSymbolEntry->flags;
		handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hUser_(std::numeric_limits<unsigned long>::quiet_NaN()),
		lastCallbackTimeStamp_(0)
{
// TODO: initialize everything else.
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
}

AdsVariable::AdsVariable(const AmsAddr &addr, std::string name,	unsigned long iGroup,
						unsigned long iOffs, unsigned long size, uint32_t dataType, unsigned long flag, std::string type,
						std::string comment):
		addr_(addr),
		name_(name),
		type_(type),
		comment_(comment),
		iGroup_(iGroup),
        iOffs_(iOffs),
        size_(size),
		dataType_(dataType),
		flags_(flag),
		handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
		hUser_(std::numeric_limits<unsigned long>::quiet_NaN()),
		lastCallbackTimeStamp_(0)
{
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
}

AdsVariable::AdsVariable(const AmsAddr & addr, std::string name, unsigned long iGroup, 
						unsigned long iOffs, unsigned long size, uint32_t dataType, unsigned long flag, std::string type, 
						std::string comment, std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr):
addr_(addr),
name_(name),
type_(type),
comment_(comment),
iGroup_(iGroup),
iOffs_(iOffs),
size_(size),
dataType_(dataType),
flags_(flag),
handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
hUser_(std::numeric_limits<unsigned long>::quiet_NaN()),
lastCallbackTimeStamp_(0),
plcDataTypesPtr_(plcDataTypesPtr)
{
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
}

AdsVariable::~AdsVariable()
{
	long  	 		 nErr;
		//std::cout << "AdsVariable::~AdsVariable for " << name_ << " , " << plcDataTypesPtr_.use_count() << std::endl;
	unregisterCallback();
	// release handle
	if (handle_ != std::numeric_limits<unsigned long>::quiet_NaN()) {
		nErr = AdsSyncWriteReq(&addr_, ADSIGRP_SYM_RELEASEHND, 0, sizeof(handle_), &handle_);
		if (nErr) std::cerr << ErrorCodeToString(nErr) << '\n';
	}
}

AdsVariable::AdsVariable(const AdsVariable & other):
	addr_(other.addr_),
	name_(other.name_),
	type_(other.type_),
	comment_(other.comment_),
	iGroup_(other.iGroup_),
	iOffs_(other.iOffs_),
	size_(other.size_),
	dataType_(other.dataType_),
	flags_(other.flags_),
	handle_(std::numeric_limits<unsigned long>::quiet_NaN()),
	hNotification_(std::numeric_limits<unsigned long>::quiet_NaN()),
	hUser_(std::numeric_limits<unsigned long>::quiet_NaN()),
	lastCallbackTimeStamp_(0),
	plcDataTypesPtr_(other.plcDataTypesPtr_)
{
	//std::cout << "AdsVariable::AdsVariable for " << other.name() << std::endl;
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
}

AdsVariable::AdsVariable(AdsVariable && other):
	addr_(other.addr_),
	name_(other.name_),
	type_(other.type_),
	comment_(other.comment_),
	iGroup_(other.iGroup_),
	iOffs_(other.iOffs_),
	size_(other.size_),
	dataType_(other.dataType_),
	flags_(other.flags_),
	handle_(other.handle_),
	hNotification_(other.hNotification_),
	hUser_(other.hUser_),
	lastCallbackTimeStamp_(other.lastCallbackTimeStamp_),
	plcDataTypesPtr_(std::move(other.plcDataTypesPtr_))
{
	//std::cout << "AdsVariable::AdsVariable move constructor for " << name_ << " , " << plcDataTypesPtr_.use_count() << std::endl;
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
}

AdsVariable & AdsVariable::operator=(const AdsVariable & other)
{
	AdsVariable tmp(other);
	*this = std::move(tmp);
	return *this;
}

AdsVariable & AdsVariable::operator=(AdsVariable && other)
{
	addr_ = other.addr_;
	name_ = other.name_;
	type_ = other.type_;
	comment_ = other.comment_;
	iGroup_ = other.iGroup_;
	iOffs_ = other.iOffs_;
	size_ = other.size_;
	dataType_ = other.dataType_;
	flags_ = other.flags_;
	handle_ = other.handle_;
	hNotification_ = other.hNotification_;
	hUser_ = other.hUser_;
	lastCallbackTimeStamp_ = other.lastCallbackTimeStamp_;
	plcDataTypesPtr_ = other.plcDataTypesPtr_;
	lastValueChar_.resize(size_);
	valueCharBeforeLastCallback_.resize(size_);
	return *this;
}



bool AdsVariable::isBaseType() const
{
	bool res = false;
	if (type_.compare(0, 7, "ARRAY [") == 0) {
		res = false;
	}
	else {
		switch (dataType_) {
		case AdsDataType::INT16:
		case AdsDataType::INT32:
		case AdsDataType::REAL32:
		case AdsDataType::REAL64:
		case AdsDataType::INT8:
		case AdsDataType::UINT8:
		case AdsDataType::UINT16:
		case AdsDataType::UINT32:
		case AdsDataType::INT64:
		case AdsDataType::UINT64:
		case AdsDataType::STRING:
		case AdsDataType::BIT:
			res = true;
			break;
		}
	}
	return res;
}


void AdsVariable::updateValue()
{
	std::lock_guard<std::mutex> lock(valueMutex_);
	if (getValue(addr_, iGroup_, iOffs_, size_, lastValueChar_.data())) {
//	if (getValue(addr_, name_, size_, lastValueChar_.data())) {
		std::cerr << "\twhen updating the value of " << name_ << std::endl;
		// TODO: Should we do something with the value
	}
	lastValue_ = std::string(lastValueChar_.data(), size_);
}


std::vector<AdsVariable> AdsVariable::children(const DataType &dataType) const
{
	std::vector<AdsVariable>	res;
	for (size_t j = 0; j < dataType.nSubItems(); j++) {
		DataType child = dataType.children(j);
		auto childPostfix = child.name();
		std::string childName = name_;
		// Don't had a '.' if is an array index
		if (childPostfix.compare(0, 1, "[") != 0) {
			childName += '.';
		}
		childName += childPostfix;
		res.emplace_back(addr_, childName, iGroup_, iOffs_ + child.offset(), child.size(),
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


void AdsVariable::setPlcDataTypes(std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr)
{
	plcDataTypesPtr_ = plcDataTypesPtr;
}

void AdsVariable::createChildren(std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr)
{
	setPlcDataTypes(plcDataTypesPtr);
	createChildren();
}

void AdsVariable::createChildren()
{
	if (!isBaseType()) {
		auto search = plcDataTypesPtr_->find(type_);
		assert(search != plcDataTypesPtr_->end());
		auto dataType = search->second;
		children_.clear();
		children_.reserve(dataType.nSubItems());
		for (size_t j = 0; j < dataType.nSubItems(); ++j) {
			DataType child = dataType.children(j);
			auto childPostfix = child.name();
			std::string childName = name_;
			// Don't had a '.' if is an array index
			if (childPostfix.compare(0, 1, "[") != 0) {
				childName += '.';
			}
			childName += childPostfix;
			children_.emplace_back(addr_, childName, iGroup_, iOffs_ + child.offset(), child.size(),
				child.dataType(), child.flags(), child.type(), child.comment(), plcDataTypesPtr_);
		}
	}
}


const std::string AdsVariable::changes()
{	
	return std::to_string(lastCallbackTimeStamp_) + "," + computeChanges(lastValueChar_, valueCharBeforeLastCallback_, 0);
}


const std::string AdsVariable::computeChanges(std::vector<char> x, std::vector<char> y, size_t offset)
{
	std::string changes;
	if (!std::equal(x.begin() + offset, x.begin() + offset + size_, y.begin() + offset)) {
		if (isBaseType()) {
			changes += name_ + " changed from " + valueAsString(y, offset) + " to " + valueAsString(x, offset) + ",";
		}
		else {
			if (children_.size() == 0) {
				if (plcDataTypesPtr_) {
					createChildren();
				}
				else {
					changes += name_ + " changed,";
				}
			}
			for (size_t i = 0; i < children_.size(); i++) {
				size_t	j0 = offset + children_[i].offset() - iOffs_;
				changes += children_[i].computeChanges(x, y, j0);
				// NB: we don't break if we find a difference just in case two children change at the same time.
			}
		}
	}
	return changes;
}


const std::string AdsVariable::valueAsString(std::vector<char> x, size_t offset) const
{
	std::string res;
	switch (dataType_) {
		case AdsDataType::INT16:
			res += std::to_string(*((int16_t*)(x.data() + offset)));
			break;
		case AdsDataType::INT32:
			res += std::to_string(*((int32_t*)(x.data() + offset)));
			break;
		case AdsDataType::REAL32:
			res += std::to_string(*((float*)(x.data() + offset)));
			break;
		case AdsDataType::REAL64:
			res += std::to_string(*((double*)(x.data() + offset)));
			break;
		case AdsDataType::INT8:
			res += std::to_string(*((int8_t*)(x.data() + offset)));
			break;
		case AdsDataType::UINT8:
			res += std::to_string(*((uint8_t*)(x.data() + offset)));
			break;
		case AdsDataType::UINT16:
			res += std::to_string(*((uint16_t*)(x.data() + offset)));
			break;
		case AdsDataType::UINT32:
			res += std::to_string(*((uint32_t*)(x.data() + offset)));
			break;
		case AdsDataType::INT64:
			res += std::to_string(*((int64_t*)(x.data() + offset)));
			break;
		case AdsDataType::UINT64:
			res += std::to_string(*((uint64_t*)(x.data() + offset)));
			break;
		case AdsDataType::STRING:
			res += "'";
			res += (x.data() + offset);
			res += "'";
			break;
		case AdsDataType::BIT:
			if (*((bool*)(x.data() + offset))) {
				res += "True";
			}
			else {
				res += "False";
			}
			break;
	}
	return res;
}


unsigned long AdsVariable::registerCallback(unsigned long cycleTime, unsigned long maxDelay)
{
	if (hNotification_ == std::numeric_limits<unsigned long>::quiet_NaN()) {
		unsigned long          nErr;
		PAmsAddr               pAddr = &addr_;
		AdsNotificationAttrib  adsNotificationAttrib;

		// set the attributes of the notification
		adsNotificationAttrib.cbLength = size_;
		adsNotificationAttrib.nTransMode = ADSTRANS_SERVERONCHA;
		adsNotificationAttrib.nMaxDelay = maxDelay;
		adsNotificationAttrib.nCycleTime = cycleTime;

		// get handle
		nErr = AdsSyncReadWriteReq(pAddr, ADSIGRP_SYM_HNDBYNAME, 0x0, sizeof(handle_), &handle_, (unsigned long) name_.size(), &(name_.front()));
		if (nErr == 1808) {
			std::cout << "Using index instead of variable name for " << name_ << std::endl;
			handle_ = std::numeric_limits<unsigned long>::quiet_NaN();
			printAmsNetId(addr_);
			printInfos();
		}
		else if (nErr) {
			std::cerr << ErrorCodeToString(nErr) << '\n';
			handle_ = std::numeric_limits<unsigned long>::quiet_NaN();
			throw std::runtime_error(ErrorCodeToString(nErr));
			return nErr;
		}

//		nErr = plc_->registerVariableCallback(this, adsNotificationAttrib);
		nErr = PLC::registerVariableCallback(this, adsNotificationAttrib);
		//std::cout << "Notification " << hNotification_ << " was created for '" << name_<< "'\n";
		std::cout.flush();

	}
	else {
		std::cout << name_ << " as already a notification attached.\n";
	}
	return hNotification_;
}


unsigned long AdsVariable::unregisterCallback()
{
	unsigned long           nErr = ADSERR_NOERR;

	if (hNotification_ != std::numeric_limits<unsigned long>::quiet_NaN()) {
		unsigned long		hNotification = hNotification_;
		nErr = PLC::unregisterVariableCallback(hUser_, hNotification_);
		//std::cout << "Notification " << hNotification << " was removed for '" << name_<< "'\n";
	}
	return nErr;
}

void AdsVariable::callback(AdsNotificationHeader* pNotification)
{
	//std::cout << " for '" << name_ << "'\n";
	assert(pNotification->cbSampleSize == size_);
	std::string value;
	{
	std::lock_guard<std::mutex> lock(valueMutex_);
	if (lastCallbackTimeStamp_ == 0) {
		valueCharBeforeLastCallback_.assign(pNotification->data, pNotification->data + size_);
	}
	lastValueChar_.assign(pNotification->data, pNotification->data + size_);
	lastValue_ = std::string(lastValueChar_.data(), size_);
	value = lastValue_;
	lastCallbackTimeStamp_ = pNotification->nTimeStamp;
	}
	if (callbackFunctions_.size() > 0) {
		for (size_t i = 0; i < callbackFunctions_.size(); i++) {
			callbackFunctions_[i](this);
		}
	}
#ifdef PYTHON
	if (enablePythonCallback_ && (pyCallbackFunctions_.size() > 0)) {
		py::gil_scoped_acquire acquire;
		for (auto f : pyCallbackFunctions_) {
				f(value);
		}
		py::gil_scoped_release gil;
	}
#endif
	valueCharBeforeLastCallback_.assign(pNotification->data, pNotification->data + size_);
}

void AdsVariable::printInfos() const
{
	std::cout << name_ << " / " << flags_ << " / " << type_ << " / " << size_  <<  " / "  << dataType_;
	std::cout << " / " << std::boolalpha << isReference();
	std::cout << " / " <<  std::hex << iGroup_ << " / " << iOffs_ << std::endl;
}

AmsAddr AdsVariable::addr()
{
	return addr_;
}


#ifdef PYTHON

py::bytes AdsVariable::valueAsByteArray()
{
	std::lock_guard<std::mutex> lock(valueMutex_);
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


// static variables
bool				AdsVariable::enablePythonCallback_ = true;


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
					py::gil_scoped_release gil; // release GIL lock
					variable.updateValue();
        		})
//        .def("registerCallback", &AdsVariable::registerCallback, R"mydelimiter(
//                Register a callback. To add a function to the callback, use 'addPyCallbackFunction'.
//
//                - **parameters**,
//                    :param cycleTime: The ADS server checks whether the variable has changed after this time interval. The unit is 100 ns.
//                    :param maxDelay: The notification's callback function is invoked at the latest when this time has elapsed. The unit is 100 ns.
//            )mydelimiter")
        .def("registerCallback", [](AdsVariable& variable, unsigned long cycleTime, unsigned long maxDelay)
        		{
    				py::gil_scoped_release gil; // release GIL lock
//    				return variable.registerCallback(100*10000, 0);
    				return variable.registerCallback(cycleTime, maxDelay);
        		})
        .def("unregisterCallback", [](AdsVariable& variable)
        		{
    				py::gil_scoped_release gil; // release GIL lock
    				return variable.unregisterCallback();
        		})
        .def("addCallbackFunction", &AdsVariable::addPyCallbackFunction)
        .def("removeAllCallbackFunctions", &AdsVariable::removeAllPyCallbackFunctions)
        .def_static("enablePythonCallback", &AdsVariable::enablePythonCallback)
        .def_static("disablePythonCallback", &AdsVariable::disablePythonCallback)
        .def("lastValueAsByteArray", &AdsVariable::lastValueAsByteArray)
        .def("lastCallbackTimeStamp", &AdsVariable::lastCallbackTimeStamp)
        .def("valueAsByteArray", &AdsVariable::valueAsByteArray)
        .def("writeValue", &AdsVariable::writeValue)
        .def("setType", &AdsVariable::setType)
        .def("children", &AdsVariable::children);
}

#endif