#include "ads.h"

#include <iostream>
#include <iomanip>

#include "variable.h"
#include "dataType.h"
#include "plc.h"


namespace py = pybind11;


void DLLVersion(uint8_t &version, uint8_t &revision, uint8_t &build)
{
  long        nTemp;
  AdsVersion* pDLLVersion;

  nTemp = AdsGetDllVersion();
  pDLLVersion = (AdsVersion *)&nTemp;
  std::cout << "Version: " << (int)pDLLVersion->version << '\n';
  std::cout << "Revision: " << (int)pDLLVersion->revision << '\n';
  std::cout << "Build: " << pDLLVersion->build << '\n';
  std::cout.flush();
  version = (int)pDLLVersion->version;
  revision = (int)pDLLVersion->revision;
  build = (int)pDLLVersion->build;
}


////////////////////////////////////////////////////////////////////////////////
// 							Python binding
////////////////////////////////////////////////////////////////////////////////

void init_variable(py::module &);
void init_PLC(py::module &);
void init_DataType(py::module &m) ;


PYBIND11_PLUGIN(ads) {
    py::module m("ads", R"pbdoc(
        Python binding for Twincat ads dll
        -----------------------

        .. currentmodule:: ads

        .. autosummary::
           :toctree: _generate

    )pbdoc");

    init_variable(m);
    init_PLC(m);
    init_DataType(m);

    m.def("DLLVersion",
    		[](void) {uint8_t version, revision, build; DLLVersion(version, revision, build);
    			  return std::make_tuple(version, revision, build); },
			R"pbdoc(
        Get DLL version
         )pbdoc");


    return m.ptr();
}
