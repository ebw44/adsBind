#include "dataType.h"

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

#include <iostream>
#include <string>



DataType::DataType(PAdsDatatypeEntry pDataType) :
		name_(PADSDATATYPENAME(pDataType)),
		comment_(PADSDATATYPECOMMENT(pDataType)),
		type_(PADSDATATYPETYPE(pDataType)),
		size_(pDataType->size),
		flags_(pDataType->flags),
		hashValue_(pDataType->hashValue),
		typeHashValue_(pDataType->typeHashValue),
		dataType_(pDataType->dataType)
{
	for (int j = 0 ; j < pDataType->subItems; j++) {
		children_.emplace_back(AdsDatatypeStructItem(pDataType, j));
	}
	if (pDataType->arrayDim > 0) {
		PAdsDatatypeArrayInfo pArrayInfo = PADSDATATYPEARRAYINFO(pDataType);
		if (pDataType->arrayDim == 1) {
			for (size_t i = pArrayInfo->lBound ; i < pArrayInfo->lBound + pArrayInfo->elements; i++) {
				children_.emplace_back(pDataType, i);
			}
		}
		else if (pDataType->arrayDim == 2) {
			size_t i0 = pArrayInfo->lBound;
			size_t imax = pArrayInfo->lBound + pArrayInfo->elements;
			pArrayInfo += 1;
			size_t j0 = pArrayInfo->lBound;
			size_t jmax = pArrayInfo->lBound + pArrayInfo->elements;
			for (size_t i = i0; i < imax; i++) {
				for (size_t j = j0 ; j < jmax; j++) {
					children_.emplace_back(pDataType, i, j);
				}
			}
		}

	}
}


DataType::DataType(PAdsDatatypeEntry pDataType, size_t i) :
		comment_(""),
		type_(PADSDATATYPETYPE(pDataType)),
		flags_(pDataType->flags),
		hashValue_(pDataType->hashValue),
		typeHashValue_(pDataType->typeHashValue),
		dataType_(pDataType->dataType)
{
	PAdsDatatypeArrayInfo pArrayInfo = PADSDATATYPEARRAYINFO(pDataType);
	size_ = pDataType->size/pArrayInfo->elements;
	name_ = "[" + std::to_string(i) + "]";
//	std::cout << name_ << std::endl;
}


DataType::DataType(PAdsDatatypeEntry pDataType, size_t i, size_t j) :
		comment_(""),
		type_(PADSDATATYPETYPE(pDataType)),
		flags_(pDataType->flags),
		hashValue_(pDataType->hashValue),
		typeHashValue_(pDataType->typeHashValue),
		dataType_(pDataType->dataType)
{
	PAdsDatatypeArrayInfo pArrayInfo = PADSDATATYPEARRAYINFO(pDataType);
	size_ = pDataType->size/pArrayInfo->elements;
	name_ = "[" + std::to_string(i) + "," + std::to_string(j) + "]";
//	std::cout << name_ << std::endl;
}


const DataType& DataType::children(size_t i) const
{
	return (children_.at(i));
}

////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_DataType(py::module &m) {
    py::class_<DataType>(m, "DataType")
        .def("name", &DataType::name)
        .def("comment", &DataType::comment)
        .def("type", &DataType::type)
        .def("size", &DataType::size)
        .def("flags", &DataType::flags)
        .def("hashValue", &DataType::hashValue)
        .def("typeHashValue", &DataType::typeHashValue)
        .def("dataType", &DataType::dataType)
        .def("nSubItems", &DataType::nSubItems)
        .def("children", &DataType::children);
}

