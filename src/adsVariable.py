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
        rootItem._children =[]
        variables = [cls(var, rootItem) for var in adsVariables]
        return variables, rootItem
        
    @property
    def name(self):
        return self.adsVar.name()

    @property
    def comment(self):
        return self.adsVar.comment()
    
    @property
    def value(self):
        return self._value()
    
    @property
    def children(self):
        if self._children is None:
            self.__createChildren()
        return self._children
        
                
    def __init__(self, adsVar = None, parent = None):
        self._children = None
        self.__setAdsVar(adsVar)
        self.parent = parent
        if parent is not None:
            parent.children.append(self)
            
    def __setAdsVar(self, adsVar):
        self.adsVar = adsVar
        if adsVar is not None:
            self.__createAdsVarLink()
        else:
            self._value = lambda:"Not available"      
        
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
            self._children= []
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
        
    def __createChildren(self):
        if False  and self.type[:5] == "ARRAY":
            minIdx = self.type[7:].split('..')[0]
            maxIdx = self.type.split('..')[1].split(']')[0]
            print self.type, minIdx, maxIdx
            self._children = [self.__class__(None, None) for i in range(int(minIdx), int(maxIdx))]
        else :
            self._children = [] 

    
    # Methods for treeview      
    def childCount(self):
        return len(self.children)
    
    def child(self, row):
        return self.children[row]
    
    def parent(self):
        return self.parent







