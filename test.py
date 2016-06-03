print "-----------------------------START-------------------------------"

import ads

import time
from struct import unpack, calcsize



addr =  [192, 168, 100, 49, 1, 1]   # simu
# addr =  [192, 168, 100, 109, 1, 1]     # davy
addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff
port = 851

# ads.status(addr, port)

# raw_input("Press a key")

variablesList = ads.variablesDeclaration(addr, port)
j = 0
for i in range(j, j+ 500):
#     if variablesList[i].type()[:5] == "ARRAY":
#     if variablesList[i].type()[:2] == "FB":
    if  variablesList[i].name()[-3:] =="PRS":
        print i, variablesList[i].name(), variablesList[i].type()
print "\n----------------------------declaration2---------------------------"
# declaration2 = ads.variablesDeclaration2(addr, port)
ads.test(addr, port, "no")
# variablesList[0].test()


print "\n--------------------------------DONE---------------------------"