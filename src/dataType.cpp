#include "dataType.h"

#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"


DataType::DataType(PAdsDatatypeEntry pDataType) :
		name_(PADSDATATYPENAME(pDataType)),
		comment_(PADSDATATYPECOMMENT(pDataType)),
		type_(PADSDATATYPETYPE(pDataType)),
		size_(pDataType->size)
{
	for (int j = 1 ; j < pDataType->subItems; j++) {
		children_.emplace_back(AdsDatatypeStructItem(pDataType, j));
	}
}




const DataType& DataType::children(size_t i) const
{
	return (children_[i]);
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
        .def("nSubItems", &DataType::nSubItems)
        .def("children", &DataType::children);
}

