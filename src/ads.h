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
        AdsVariable(const std::string &name) : name(name) { }
        void setName(const std::string &name_) { name = name_; }
        const std::string &getName() const { return name; }
        double value() const;

    private:
        std::string name;
        AmsAddr addr;


};

