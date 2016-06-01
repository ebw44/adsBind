from struct import unpack, calcsize

import ads


class Variable(object):
    
    __typeMapping = {"BOOL":b'?',         
               "SINT":b'b',               "BYTE":b'B', 
               "INT":b'h',                "WORD":b'H', "UINT":b'H',
               "DINT":b'i',               "DWORD":b'I', "UDINT":b'L',
               "LINT":b'q',               "ULINT":b'Q',
               "REAL":b'f',
               "LREAL":b'd', 
#                "TIME":b'I'
               }
    
    @classmethod
    def getVariablesDeclaration(cls):
        addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff
        port = 851
        adsVariables = ads.variablesDeclaration(addr, port)
        rootItem = cls(None)
        variables = [cls(var, rootItem) for var in adsVariables]
        return variables, rootItem
        
    @property
    def name(self):
        return self.adsVar.name()

#     @property
#     def type(self):
#         return self.adsVar.type()
    
    @property
    def comment(self):
        return self.adsVar.comment()
    
    @property
    def value(self):
        return self._value()
        
    def __init__(self, adsVar = None, parent = None):
        self.adsVar = adsVar
        if adsVar is not None:
            self.__createAdsVarLink()
        else:
            self._value = lambda : "Not available"
        self.children = []
        self.parent = parent
        if parent is not None:
            parent.children.append(self)
        
    def __createAdsVarLink(self):
#         print self.adsVar.name(), self.adsVar.type(), self.adsVar.size()
        self.type = self.adsVar.type()    
        if self.type in self.__typeMapping.keys():
            frt = self.__typeMapping[self.type]
            def getValue():
                data = self.adsVar.valueAsByteArray()
                res = unpack(int(self.adsVar.size()/calcsize(frt))*frt, data)
                return res[0]
            self._value = getValue
        elif self.type[:5] == "ARRAY":
            self._value = lambda : "Available in array elements"
#             elementType =  self.type.split('OF ')[-1]
#             if elementType in self.__typeMapping.keys():
#                 frt = self.__typeMapping[elementType]
#                 data = self.adsVar.valueAsByteArray()
#                 res = unpack(int(self.adsVar.size()/calcsize(frt))*frt, data)
# #                 print '\t', res
#                 return ','.join([str(x) for x in res])
#             else:
#                 return "Not available"
        else:
            self._value = lambda : "Not available"
        
                    

    # Methods for treeview      
    def childCount(self):
        return len(self.children)
    
    def child(self, row):
        return self.children[row]
    
    def parent(self):
        return self.parent







