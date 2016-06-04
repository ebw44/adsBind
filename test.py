print "-----------------------------START-------------------------------"

import ads

import time
from struct import unpack, calcsize



addr =  [192, 168, 100, 49, 1, 1]   # simu
# addr =  [192, 168, 100, 109, 1, 1]     # davy
# addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
# addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546

port = 851

print ads.DLLVersion()
plc = ads.PLC(addr, port)
status = plc.status()
print status
plc.getVariablesDeclaration()
pvar = plc.variables()
print len(pvar)
print pvar[0].name()
print len(plc.symbols())
print len(plc.dataType())

print "-------------------------------Parsing datatype"
plc.test()

print "\n--------------------------------DONE---------------------------"
