#pragma once

#define NOMINMAX
#include <windows.h>
#include <vector>

// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// pybind11 for python binding
#ifdef PYTHON
#include <pybind11/pybind11.h>
namespace py = pybind11;
#endif

class DataType
{
public:
	DataType() {}
	DataType(PAdsDatatypeEntry pDataType) ;
	DataType::DataType(PAdsDatatypeEntry pDataType, std::string	name, uint32_t offset, uint32_t size) ;

	const std::string&	   name()       	   const { return name_; }
	const std::string&	   comment()		   const { return comment_; }
	const std::string&     type()  	           const { return type_; }
	uint32_t         	   size()  	 	       const { return size_; }
	uint32_t         	   offset()  	 	   const { return offs_; }
	uint32_t         	   flags() 	 	       const { return flags_; }
	uint32_t         	   hashValue() 	       const { return hashValue_; }
	uint32_t         	   typeHashValue()     const { return typeHashValue_; }
	uint32_t         	   dataType() 	       const { return dataType_; }
	size_t   			   nSubItems()         const { return children_.size(); }
	const DataType&        children(size_t i)    const;


private:
    std::string				name_;
	std::string				type_;
	std::string				comment_;
	uint32_t         	 	size_;
	uint32_t         	 	offs_;
	uint32_t	        	dataType_;
	uint32_t				flags_;
	uint32_t	        	hashValue_;
	uint32_t	        	typeHashValue_;
	std::vector<DataType>	children_;

};

