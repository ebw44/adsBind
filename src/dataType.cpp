#include "dataType.h"

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

#include <iostream>
#include <string>



DataType::DataType(PAdsDatatypeEntry pDataType) :
		name_(PADSDATATYPENAME(pDataType)),
		type_(PADSDATATYPETYPE(pDataType)),
		comment_(PADSDATATYPECOMMENT(pDataType)),
		size_(pDataType->size),
		offs_(pDataType->offs),
		dataType_(pDataType->dataType),
		flags_(pDataType->flags),
		hashValue_(pDataType->hashValue),
		typeHashValue_(pDataType->typeHashValue)
{
	for (int j = 0 ; j < pDataType->subItems; j++) {
		children_.emplace_back(AdsDatatypeStructItem(pDataType, j));
	}
	if (pDataType->arrayDim > 0) {
		PAdsDatatypeArrayInfo pArrayInfo = PADSDATATYPEARRAYINFO(pDataType);
		if (pDataType->arrayDim == 1) {
			uint32_t baseSize = pDataType->size/pArrayInfo->elements;		// TODO: is it always right or can we have padding
			uint32_t offset = 0;
			for (size_t i = pArrayInfo->lBound ; i < pArrayInfo->lBound + pArrayInfo->elements; i++) {
				std::string name = "[" + std::to_string(i) + "]";
				children_.emplace_back(pDataType, name, offset, baseSize);
				offset += baseSize;
			}
		}
		else if (pDataType->arrayDim == 2) {
			// Find the bounds of the 2 dimensions and the size of each element (= total size/ni/nj)
			uint32_t baseSize = pDataType->size;
			size_t i0 = pArrayInfo->lBound;
			size_t imax = pArrayInfo->lBound + pArrayInfo->elements;
			baseSize /= pArrayInfo->elements;
			pArrayInfo += 1;
			size_t j0 = pArrayInfo->lBound;
			size_t jmax = pArrayInfo->lBound + pArrayInfo->elements;
			baseSize /= pArrayInfo->elements;
			uint32_t offset = 0;
			for (size_t i = i0; i < imax; i++) {			// The C order of the array has been check by comparison with iOffset returned using the element name.
				for (size_t j = j0 ; j < jmax; j++) {
					std::string name = "[" + std::to_string(i) + "," + std::to_string(j) + "]";
					children_.emplace_back(pDataType, name, offset, baseSize);
					offset += baseSize;
				}
			}
		}
		else {
			throw std::runtime_error("Array of dim > 2 as not been implemented");
		}

	}
}


DataType::DataType(PAdsDatatypeEntry pDataType, std::string	name, uint32_t offset, uint32_t size) :
    	name_(name),
		type_(PADSDATATYPETYPE(pDataType)),
		comment_(""),
		size_(size),
		offs_(offset),
		dataType_(pDataType->dataType),
		flags_(pDataType->flags),
		hashValue_(pDataType->hashValue),
		typeHashValue_(pDataType->typeHashValue)
{
}


const DataType& DataType::children(size_t i) const
{
	return (children_.at(i));
}


#ifdef PYTHON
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
    	.def("offset", &DataType::offset)
        .def("children", &DataType::children);
}

#endif
