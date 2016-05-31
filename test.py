import ads
import time
from struct import unpack, calcsize

typeMapping = {"BOOL":b'?',         
               "SINT":b'b',               "BYTE":b'B', 
               "INT":b'h',                "WORD":b'H', "UINT":b'H',
               "DINT":b'i',               "DWORD":b'I', "UDINT":b'L',
               "LINT":b'q',               "ULINT":b'Q',
               "REAL":b'f',
               "LREAL":b'd', 
#                "TIME":b'I'
               }

addr =  [192, 168, 100, 49, 1, 1]   # simu
# addr =  [192, 168, 100, 109, 1, 1]     # davy
addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff
port = 851

ads.status(addr, port)

variablesList = ads.variablesDeclaration(addr, port)

print "\n-------------------------------------\nPersistent Variables"
for var in variablesList:
    if var.isPersistent():
#     if var.type().split(' ')[0] in typeMapping.keys():        # only simple data type
#     if True:
        print var.name(), var.type(), var.size()
        if var.type()[:6] == "STRING":
            value = var.valueAsString()
            print var.type(), value
        elif var.type() in typeMapping.keys():
            data = var.valueAsByteArray()
            frt = typeMapping[var.type()]
            print '\t', unpack(int(var.size()/calcsize(frt))*frt, data)     
        elif var.type()[:5] == "ARRAY":
            varType =  var.type().split('OF ')[-1]
            if varType in typeMapping.keys():
                data = var.valueAsByteArray()
                frt = typeMapping[varType]
                print '\t', unpack(int(var.size()/calcsize(frt))*frt, data)
        else:
            pass
        
variables = {var.name(): var for var in variablesList}
value = variables["GreenVaribles.ToGombocCounter"].valueAsByteArray()
print len(value), unpack(b'H', value)
value = ads.getValue(addr, port,"GreenVaribles.ToGombocCounter", 2)
print len(value), unpack(b'H', value)
# value = ads.getValue(addr, port,"GreenVaribles.ControlButtons_PRS[1].FaultTimer_PT", 4)
# print len(value), unpack(b'f', value)

        
print "\n--------------------------------------\ntest DONE"