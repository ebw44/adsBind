#pragma once

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// pybind11 for python binding
#include <pybind11/pybind11.h>
namespace py = pybind11;

#include "dataType.h"


class AdsVariable {
    public:
        AdsVariable(const AmsAddr &addr, std::string name);
        AdsVariable(const AmsAddr &addr, const PAdsSymbolEntry pAdsSymbolEntry);
        AdsVariable::AdsVariable(const AmsAddr &addr, std::string name, unsigned long iGroup,
        						unsigned long	iOffs, unsigned long size);
        AdsVariable::AdsVariable(const AmsAddr &addr, std::string name, unsigned long iGroup,
        						unsigned long	iOffs, unsigned long size , uint32_t dataType,
								 unsigned long flag, std::string type, std::string comment);
		const std::string	   &name()       	   const { return name_; }
		bool  			 	   isPersistent()	   const { return (flags_ & ADSSYMBOLFLAG_PERSISTENT) != 0;}
		bool  			 	   isReference()	   const { return (flags_ & ADSSYMBOLFLAG_REFERENCETO) != 0;}
		bool  			 	   isReadOnly()	       const { return (flags_ & ADSSYMBOLFLAG_READONLY) != 0;}
		const std::string	   &comment()		   const { return comment_; }
		const std::string	   &type()  	       const { return type_; }
		void				   setType(std::string type) { type_ = type; }
		unsigned	long	   dataType()  	       const { return dataType_; }
		unsigned	long	   size()  	 	       const { return size_; }
		unsigned	long	   flags()  	 	   const { return flags_; }
		unsigned	long	   group()  	 	   const { return iGroup_; }
		unsigned	long	   offset()  	 	   const { return iOffs_; }


        void	    	        updateValue();
        py::bytes    	        lastValueAsByteArray() const { return lastValue_ ;}
        py::bytes    	        valueAsByteArray();
        long					writeValue(py::bytes value);
    	std::vector<AdsVariable>	children(const DataType &dataType)     const;
        py::bytes			    adsSymbolEntry()   const;

    	void				   printInfos() const;

    private:
        AmsAddr                 addr_;
        std::string				name_;
    	std::string				type_;
    	std::string				comment_;
    	unsigned	long		iGroup_;			// indexGroup of symbol: input, output etc.
    	unsigned	long		iOffs_;		        // indexOffset of symbol
    	unsigned	long		size_;		        // size of symbol ( in bytes, 0 = bit )
    	unsigned	long		dataType_;	        // adsDataType of symbol
    	unsigned	long		flags_;

    	std::string				lastValue_;			// lastValue received through ADS
    	std::vector<char>		lastValueChar_;			// lastValue received through ADS

};
