#pragma once

#define NOMINMAX
#include <windows.h>
#include <functional>
#include <vector>
#include <memory>
#include <map>

// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// Some ADSSYMBOLFLAG were removed from TcAdsDef, adding the values from Beckhoff's official repository to keep compatibility
// https://github.com/Beckhoff/ADS/blob/d6b2a895330bcb6e541ee662cec091bede287d4b/AdsLib/standalone/AdsDef.h#L432
#ifndef ADSSYMBOLFLAG_REFERENCETO
#define ADSSYMBOLFLAG_REFERENCETO ((uint32_t)(1 << 2))
#endif
#ifndef ADSSYMBOLFLAG_READONLY
#define ADSSYMBOLFLAG_READONLY ((uint32_t)(1 << 5))
#endif

// pybind11 for python binding
#ifdef PYTHON
#include <pybind11/pybind11.h>
namespace py = pybind11;
#endif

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
		AdsVariable::AdsVariable(const AmsAddr &addr, std::string name, unsigned long iGroup,
								unsigned long	iOffs, unsigned long size, uint32_t dataType,
								unsigned long flag, std::string type, std::string comment,
								std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr);
		~AdsVariable();
		AdsVariable();
		AdsVariable(const AdsVariable& other);
		AdsVariable(AdsVariable&& other);
		AdsVariable& operator=(const AdsVariable& other);
		AdsVariable& operator=(AdsVariable&& other);

		const std::string	   &name()       	   const { return name_; }
		bool  			 	   isPersistent()	   const { return (flags_ & ADSSYMBOLFLAG_PERSISTENT) != 0;}
		bool  			 	   isReference()	   const { return (flags_ & ADSSYMBOLFLAG_REFERENCETO) != 0;}
		bool  			 	   isReadOnly()	       const { return (flags_ & ADSSYMBOLFLAG_READONLY) != 0;}
		bool				   isBaseType()		   const ;
		const std::string	   &comment()		   const { return comment_; }
		const std::string	   &type()  	       const { return type_; }
		void				   setType(std::string type) { type_ = type; }
		unsigned	long	   dataType()  	       const { return dataType_; }
		unsigned	long	   size()  	 	       const { return size_; }
		unsigned	long	   flags()  	 	   const { return flags_; }
		unsigned	long	   group()  	 	   const { return iGroup_; }
		unsigned	long	   offset()  	 	   const { return iOffs_; }
		unsigned	long	   handle()  	 	   const { return handle_; }
		unsigned	long	   &hNotification()    		 { return hNotification_; }
		void				   setUserHandle(uint32_t hUser)   		 { hUser_ = hUser; }
		std::string    	       value();

        unsigned long			registerCallback(unsigned long cycleTime, unsigned long maxDelay);
        unsigned long			unregisterCallback();
        void					callback(AdsNotificationHeader* pNotification);

        void	    	        updateValue();
        int64_t            		lastCallbackTimeStamp() const { return lastCallbackTimeStamp_;}
    	std::vector<AdsVariable>	children(const DataType &dataType)     const;
		void					createChildren(std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr);
    	void					printInfos() const;
    	AmsAddr					addr();

		void					addCallbackFunction(std::function<int(AdsVariable * const)> func) { callbackFunctions_.push_back(func); }
		const std::string	    changes();

#ifdef PYTHON
        py::bytes    	        lastValueAsByteArray() const { return lastValue_ ;}
        py::bytes    	        valueAsByteArray();
		void					addPyCallbackFunction(std::function<int(py::bytes)> func) { pyCallbackFunctions_.push_back(func); }
        void					removeAllPyCallbackFunctions()	{ pyCallbackFunctions_.clear(); }
        static void				enablePythonCallback()	{ enablePythonCallback_ = true; }
        static void				disablePythonCallback()	{ enablePythonCallback_ = false; }
        long					writeValue(py::bytes value);
#endif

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
		std::vector<char>		lastValueChar_;		// lastValue received through ADS
		std::vector<char>		valueCharBeforeLastCallback_;		// lastValue before callback
    	int64_t            		lastCallbackTimeStamp_;	// time of the last callback

		std::vector<AdsVariable>		children_;
		std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr_;

    	unsigned long			handle_;			// variable handle
    	unsigned long			hNotification_;		// notification handle
    	uint32_t				hUser_;				// user handle for notification

		std::vector<std::function<int(AdsVariable * const)>>	callbackFunctions_;

		const std::string		computeChanges(std::vector<char> x, std::vector<char> y, size_t offset);
		const std::string		valueAsString(std::vector<char> x, size_t offset) const;
		void					createChildren();
		void					setPlcDataTypes(std::shared_ptr<std::map<std::string, DataType>> plcDataTypesPtr);

#ifdef PYTHON
    	static bool				enablePythonCallback_;
		std::vector<std::function<int(py::bytes)>>	pyCallbackFunctions_;
#endif
};
