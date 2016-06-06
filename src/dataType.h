#pragma once

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

// pybind11 for python binding
#include <pybind11/pybind11.h>
namespace py = pybind11;

#include <iostream>

class DataType
{
public:
	DataType() {}
	DataType(PAdsDatatypeEntry pDataType) ;

	const std::string	   &name()       	   const { return name_; }
	const std::string	   &comment()		   const { return comment_; }
	const std::string	   &type()  	       const { std::cout << type_ << std::endl; return type_; }
	uint32_t         	   size()  	 	       const { return size_; }
	uint16_t			   nSubItems()         const { return nSubItems_; }


private:

    std::string				name_;
	std::string				type_;
	std::string				comment_;
	uint32_t         	 	size_;
	uint16_t			    nSubItems_;

};

