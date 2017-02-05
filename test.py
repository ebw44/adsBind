from __future__ import division, print_function
print("-----------------------------START-------------------------------")

import ads

import time
from struct import unpack, calcsize

__typeMapping = {"BOOL":b'?',         
           "SINT":b'b',               "BYTE":b'B', 
           "INT":b'h',                "WORD":b'H', "UINT":b'H',
           "DINT":b'i',               "DWORD":b'I', "UDINT":b'L',
           "LINT":b'q',               "ULINT":b'Q',
           "REAL":b'f',
           "LREAL":b'd', 
            "TIME":b'I',
           }

addr =  [192, 168, 14, 32, 1, 1]   # simu
# addr =  [192, 168, 100, 49, 1, 1]   # simu
# addr =  [192, 168, 100, 109, 1, 1]     # davy
# addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
# addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546

port = 851

plc = ads.PLC(addr, port)

if False:
    print(ads.DLLVersion())
    status = plc.status()
    print(status)
    
plc.queryVariablesDeclaration()

if False:
    pvar = plc.variables()
    print(len(pvar))
    print(pvar[0].name())
    print(len(plc.symbols()))
    print("-------------------------------Parsing datatype")
    dataTypes = plc.dataTypes()
    print(len(dataTypes))
    for var in pvar[0:]:
        varType = var.type()
        if varType not in __typeMapping and not varType[:6] == "STRING"  :
            print(var.name(), '\t', varType, dataTypes[var.type()].nSubItems())
            varChild = var.children(dataTypes[var.type()])
            
if True: 
    dataTypes = plc.dataTypes()
    for name, dt in dataTypes.iteritems():
        dtContains = "ETNZLIBRARY.ST_Button"
        dtContains = "CANopenDevice"
        if dtContains in name and not "REFERENCE" in name and dt.size() <= 8:
            print("{:6} , {:4} , {}".format(dt.size(), dt.nSubItems(), dt.name()))
            print([dt.children(i).size() for i in range(dt.nSubItems())])
            print([dt.children(i).offset() for i in range(dt.nSubItems())])

print("\n--------------------------------DONE---------------------------")
