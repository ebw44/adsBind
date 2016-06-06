#include "dataType.h"


DataType::DataType(PAdsDatatypeEntry pDataType) :
		name_(PADSDATATYPENAME(pDataType)),
		comment_(PADSDATATYPECOMMENT(pDataType)),
		type_(PADSDATATYPETYPE(pDataType)),
		size_(pDataType->size),
		nSubItems_(pDataType->subItems)
{
//	std::cout << name_ << '\t' << type_ << '\t' << comment_ << std::endl;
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
        .def("nSubItems", &DataType::nSubItems);
}

