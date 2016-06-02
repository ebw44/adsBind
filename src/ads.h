#pragma once

// pybind11 for python binding
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <windows.h>

// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"
#include "C:\sdk\TcAdsDll\Include\TcAdsApi.h"

namespace py = pybind11;


class AdsVariable {
    public:
        AdsVariable(const std::string &name) : name_(name) { }
        AdsVariable(const AmsAddr &addr, const PAdsSymbolEntry pAdsSymbolEntry);
        const std::string	 &name()       	 const	 { return name_; }
        bool  			 	 isPersistent()	  		 {return flags_ & ADSSYMBOLFLAG_PERSISTENT;}
        const std::string	 &comment()		 const	 { return comment_; }
        const std::string	 &type()  	 	 const 	 { return type_; }
        unsigned	long	 size()  	 	 const 	 { return size_; }


        double				 value()		 const;
        py::bytes    	     valueAsByteArray() const;
        std::vector<double>  valueAsArray()  const;
        py::bytes			 adsSymbolEntry() const;
        void				 test();

    private:
        AmsAddr                 addr_;
        std::string				name_;
    	unsigned	long		iGroup_;			// indexGroup of symbol: input, output etc.
    	unsigned	long		iOffs_;			// indexOffset of symbol
    	unsigned	long		size_;			// size of symbol ( in bytes, 0 = bit )
    	unsigned	long		dataType_;		// adsDataType of symbol
    	std::string				type_;
    	unsigned	long		flags_;
    	std::string				comment_;

    	AdsSymbolEntry          adsSymbolEntry_;

};

