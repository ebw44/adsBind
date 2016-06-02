#pragma once

// pybind11 for python binding
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <windows.h>

#include <minwindef.h>
// Base types
typedef unsigned long ULONG;
typedef ULONG *PULONG;
typedef unsigned short USHORT;
typedef USHORT *PUSHORT;
typedef unsigned char UCHAR;
//typedef UCHAR *PUCHAR;
//typedef unsigned long       DWORD;
typedef int                 BOOL;
typedef unsigned char       BYTE;
typedef unsigned short      WORD;
//typedef float               FLOAT;
//typedef FLOAT               *PFLOAT;
typedef BYTE            *PBYTE;

typedef int                 INT;
typedef unsigned int        UINT;
//typedef unsigned int        *PUINT;
typedef char CHAR;
typedef CHAR *PCHAR, *LPCH, *PCH;
#define VOID void
typedef void *PVOID;

#define ASSERT assert
//#define TRUE true
//#define FALSE false
typedef std::string		CString;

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

///////////////////////////////////////////////////////////////////////////////
class CAdsSymbolInfo
{
public:
	CAdsSymbolInfo() : m_pEntry(NULL) {};
	ULONG		iGrp;				//
	ULONG		iOffs;			//
	ULONG		size;				// size of datatype ( in bytes )
	ULONG		offs;				// offs of dataitem in parent datatype ( in bytes )
	ULONG		dataType;		// adsDataType of symbol (if alias)
	ULONG		flags;			//
	CString	name;
	CString	fullname;
	CString	type;
	CString	comment;
	PAdsDatatypeEntry	m_pEntry;
};

///////////////////////////////////////////////////////////////////////////////
// CAdsParseSymbols
class CAdsParseSymbols
{
public:
	CAdsParseSymbols(PVOID pSymbols, UINT nSymSize, PVOID pDatatypes=NULL, UINT nDTSize=0);
	virtual	~CAdsParseSymbols();

	virtual	UINT	SymbolCount()
		{ return m_nSymbols; }
	virtual	UINT	DatatypeCount()
		{ return m_nDatatypes; }
	virtual	PAdsSymbolEntry	Symbol(UINT sym)
		{ return (sym < m_nSymbols) ? m_ppSymbolArray[sym] : NULL; }
	virtual	BOOL	Symbol(UINT sym, CAdsSymbolInfo& info);
	virtual	PCHAR	SymbolName(UINT sym)
		{ return (sym < m_nSymbols) ? PADSSYMBOLNAME(m_ppSymbolArray[sym]) : NULL; }
	virtual	PCHAR	SymbolType(UINT sym)
		{ return (sym < m_nSymbols) ? PADSSYMBOLTYPE(m_ppSymbolArray[sym]) : NULL; }
	virtual	PCHAR	SymbolComment(UINT sym)
		{ return (sym < m_nSymbols) ? PADSSYMBOLCOMMENT(m_ppSymbolArray[sym]) : NULL; }
	virtual	UINT	SubSymbolCount(UINT sym);
	virtual	UINT	SubSymbolCount(PCHAR sType);
	virtual	UINT	SubSymbolCount(PAdsDatatypeEntry	pEntry);
	virtual	BOOL	SubSymbolInfo(CAdsSymbolInfo main, UINT sub, CAdsSymbolInfo& info);
protected:
	virtual	PAdsDatatypeEntry	GetTypeByName(CString sType);

	PBYTE							m_pSymbols;
	PBYTE							m_pDatatypes;
	UINT							m_nSymbols;
	UINT							m_nDatatypes;
	UINT							m_nSymSize;
	UINT							m_nDTSize;
	PPAdsSymbolEntry			m_ppSymbolArray;
	PPAdsDatatypeEntry		m_ppDatatypeArray;
	BYTE							m_bufGetTypeByNameBuffer[300];
};
