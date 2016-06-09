#include "adsTools.h"

#define NOMINMAX
#include <windows.h>
// ADS headers
#include "C:\sdk\TcAdsDll\Include\TcAdsDef.h"

// ADS Return Code
std::string ErrorCodeToString(size_t nErr)
{
	std::string res;
	res += "Ads error " + std::to_string(nErr) + " : ";

	switch (nErr)
	{
	case ADSERR_DEVICE_ERROR:			    	 res += "Error class < device error >"; break;
	case ADSERR_DEVICE_SRVNOTSUPP:	    	 res += "Service is not supported by server"; break;
	case ADSERR_DEVICE_INVALIDGRP: 	    	 res += "invalid indexGroup"; break;
	case ADSERR_DEVICE_INVALIDOFFSET:	    	 res += "invalid indexOffset"; break;
	case ADSERR_DEVICE_INVALIDACCESS:	    	 res += "reading/writing not permitted"; break;
	case ADSERR_DEVICE_INVALIDSIZE:	    	 res += "parameter size not correct"; break;
	case ADSERR_DEVICE_INVALIDDATA:	    	 res += "invalid parameter value(s)"; break;
	case ADSERR_DEVICE_NOTREADY:		    	 res += "device is not in a ready state"; break;
	case ADSERR_DEVICE_BUSY:			    	 res += "device is busy"; break;
	case ADSERR_DEVICE_INVALIDCONTEXT:    	 res += "invalid context (must be InWindows)"; break;
	case ADSERR_DEVICE_NOMEMORY:		    	 res += "out of memory"; break;
	case ADSERR_DEVICE_INVALIDPARM:	    	 res += "invalid parameter value(s)"; break;
	case ADSERR_DEVICE_NOTFOUND:		    	 res += "not found (files, ...)"; break;
	case ADSERR_DEVICE_SYNTAX:		    	 res += "syntax error in comand or file"; break;
	case ADSERR_DEVICE_INCOMPATIBLE:	    	 res += "objects do not match"; break;
	case ADSERR_DEVICE_EXISTS:		    	 res += "object already exists"; break;
	case ADSERR_DEVICE_SYMBOLNOTFOUND:    	 res += "symbol not found"; break;
	case ADSERR_DEVICE_SYMBOLVERSIONINVALID:   res += "symbol version invalid"; break;
	case ADSERR_DEVICE_INVALIDSTATE:		     res += "server is in invalid state"; break;
	case ADSERR_DEVICE_TRANSMODENOTSUPP:	     res += "AdsTransMode not supported"; break;
	case ADSERR_DEVICE_NOTIFYHNDINVALID:	     res += "Notification handle is invalid"; break;
	case ADSERR_DEVICE_CLIENTUNKNOWN:		     res += "Notification client not registered	"; break;
	case ADSERR_DEVICE_NOMOREHDLS:		     res += "no more notification handles	"; break;
	case ADSERR_DEVICE_INVALIDWATCHSIZE:	     res += "size for watch to big	"; break;
	case ADSERR_DEVICE_NOTINIT:			     res += "device not initialized	"; break;
	case ADSERR_DEVICE_TIMEOUT:			     res += "device has a timeout"; break;
	case 1861:							     res += "timeout elapsed"; break;
	case ADSERR_DEVICE_NOINTERFACE:		     res += "query interface failed"; break;
	case ADSERR_DEVICE_INVALIDINTERFACE:	     res += "wrong interface required"; break;
	case ADSERR_DEVICE_INVALIDCLSID:		     res += "class ID is invalid"; break;
	case ADSERR_DEVICE_INVALIDOBJID:		     res += "object ID is invalid"; break;
	case ADSERR_DEVICE_PENDING:			     res += "request is pending"; break;
	case ADSERR_DEVICE_ABORTED:			     res += "request is aborted"; break;
	case ADSERR_DEVICE_WARNING:			     res += "signal warning"; break;
	case ADSERR_DEVICE_INVALIDARRAYIDX:	     res += "invalid array index"; break;
	case ADSERR_DEVICE_SYMBOLNOTACTIVE:	     res += "symbol not active -> release handle and try again"; break;
	case ADSERR_DEVICE_ACCESSDENIED:		     res += "access denied"; break;
	case ADSERR_DEVICE_LICENSENOTFOUND:	     res += "no license found"; break;
	case ADSERR_DEVICE_LICENSEEXPIRED:	     res += "license expired"; break;
	case ADSERR_DEVICE_LICENSEEXCEEDED:	     res += "license exceeded"; break;
	case ADSERR_DEVICE_LICENSEINVALID:	     res += "license invalid"; break;
	case ADSERR_DEVICE_LICENSESYSTEMID:	     res += "license invalid system id"; break;
	case ADSERR_DEVICE_LICENSENOTIMELIMIT:     res += "license not time limited"; break;
	case ADSERR_DEVICE_LICENSEFUTUREISSUE:     res += "license issue time in the future"; break;
	case ADSERR_DEVICE_LICENSETIMETOLONG:	     res += "license time period to long"; break;
	case ADSERR_DEVICE_EXCEPTION:			     res += "exception in device specific code"; break;
	case ADSERR_DEVICE_LICENSEDUPLICATED:	     res += "license file read twice"; break;
	case ADSERR_DEVICE_SIGNATUREINVALID:	     res += "invalid signature"; break;
	case ADSERR_DEVICE_CERTIFICATEINVALID:     res += "public key certificate"; break;


	default:
		break;
	}
	res += "\n";
	return res;
}
