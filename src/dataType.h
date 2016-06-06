#pragma once

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// pybind11 for python binding
#include <pybind11/pybind11.h>
namespace py = pybind11;


class DataType
{
public:
	DataType() {}
	DataType(PAdsDatatypeEntry pDataType) ;
	DataType::DataType(PAdsDatatypeEntry pDataType, size_t i) ;
	DataType::DataType(PAdsDatatypeEntry pDataType, size_t i, size_t j) ;

	const std::string&	   name()       	   const { return name_; }
	const std::string&	   comment()		   const { return comment_; }
	const std::string&     type()  	           const { return type_; }
	uint32_t         	   size()  	 	       const { return size_; }
	size_t   			   nSubItems()         const { return children_.size(); }
	const DataType&        children(size_t)    const;


private:
	std::vector<DataType>	children_;
    std::string				name_;
	std::string				type_;
	std::string				comment_;
	uint32_t         	 	size_;

};

