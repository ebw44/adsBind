#include "plc.h"

#include <iostream>
#include <tuple>
#include <functional>

AmsAddr _getAmsAddr(const std::array<uint8_t, 6>  &address, unsigned short port) {
    AmsAddr               Addr;
    PAmsAddr              pAddr = &Addr;

    // Setup the AmsAddr from parameters
    int i = 0;
    for (auto item : address) {
        pAddr->netId.b[i++] = item;
    }
    pAddr->port = port;

    return Addr;
}


void _status(AmsAddr addr, unsigned short &adsState, unsigned short &deviceState)
{
	long  	 		 nErr;
	PAmsAddr   		 pAddr = &addr;

	nErr = AdsSyncReadStateReq(pAddr, &adsState, &deviceState);
	if (nErr)
		std::cerr << "Error: AdsSyncReadStateReq: " << nErr << '\n';
	else
	{
		std::cout << "AdsState: " << adsState << '\n';
		std::cout << "DeviceState: " << deviceState << '\n';
	}
	std::cout.flush();
}



PLC::PLC(const std::array<uint8_t, 6>  &address, unsigned short port):
		addr_(_getAmsAddr(address, port))
{
	long  	 		 nPort;
	// Open communication port on the ADS router
	nPort = AdsPortOpen();
}


PLC::~PLC()
{
	long  	 		 nErr;
	// Close communication port
	nErr = AdsPortClose();
	if (nErr) std::cerr << "Error: AdsPortClose: " << nErr << '\n';

	std::cout << "PLC ";
	for( int i = 0 ; i < 6 ; i ++ ){
		std::cout << (uint8_t)addr_.netId.b[i] + 0 << ".";
	}
	std::cout << " destructor\n";
}


void PLC::updateStatus()
{
	_status(addr_, adsState_, deviceState_);
}


void PLC::test()
{

	std::cout << "test" << std::endl;

	std::cout << "test Done" << std::endl;
}



////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_PLC(py::module &m) {
    py::class_<PLC>(m, "PLC")
		.def(py::init<const std::array<uint8_t, 6>  &, unsigned short >())
        .def("status", &PLC::status);
}
