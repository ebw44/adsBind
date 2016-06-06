from struct import unpack, calcsize


class Variable(object):
    
    __typeMapping = {"BOOL":b'?',         
               "SINT":b'b',               "BYTE":b'B', 
               "INT":b'h',                "WORD":b'H', "UINT":b'H',
               "DINT":b'i',               "DWORD":b'I', "UDINT":b'L',
               "LINT":b'q',               "ULINT":b'Q',
               "REAL":b'f',
               "LREAL":b'd', 
                "TIME":b'I'
               }
    __typeIgnore = ["PVOID"]
    
    
    @classmethod
    def getVariablesDeclaration(cls, plc):
        plc.getVariablesDeclaration()
        adsVariables = plc.variables()
        rootItem = cls(plc)
        nDot = 0
        variables = {}
        while (nDot < 10 and len(adsVariables) > 0):
            for var in adsVariables:
                varName = var.name()
                if varName.count('.') == nDot:
                    if nDot == 0:
                        parent = rootItem
                    else :
                        try:
                            parentName = varName.rsplit('.')[0]
                            parent = variables[parentName]
                        except KeyError as e:
                            if nDot == 1 :
                                parent = cls(plc, None, rootItem, parentName)
                                variables[parentName] = parent
                            else:
                                raise e
                    variables[varName] = cls(plc, var, parent)
#                     adsVariables.remove(var)
            nDot += 1
#         variables.append([cls(plc, var, rootItem) for var in adsVariables if var.isPersistent()])
        return variables.values(), rootItem
        
    @property
    def name(self):
        return self._name

    @property
    def fullName(self):
        return self._fullName

    @property
    def comment(self):
        return self._comment
    
    @property
    def value(self):
        return self._value()
    
    @property
    def children(self):
        if self._children is None:
            self.__createChildren()
        return self._children
        
                
    def __init__(self, plc, adsVar = None, parent = None, name = None):
        self._plc = plc
        self.parent = parent
        self.__setAdsVar(adsVar)
        if parent is not None:
            parent.children.append(self)
        if name is not None:
            self._name = name
            self._fullName = name
            
    def __setAdsVar(self, adsVar):
        '''
        Get attributs from Ads variable or use default value
        :param adsVar:
        '''
        self._adsVar = adsVar
        if adsVar is not None:
            self._children = None
            self.__createAdsVarLink()
            self._fullName = self._adsVar.name()
            self._name = self._fullName.rsplit('.')[-1]
            self._comment = self._adsVar.comment()
        else:
            self._children = []
            self._value = lambda:"Not available" 
            self._comment = ""
            self.type = ""
        
    def __createAdsVarLink(self):
        '''
        Create function to get values from adsVariable
        '''
        self.type = self._adsVar.type()    
        if self.type in self.__typeMapping.keys():
            frt = self.__typeMapping[self.type]
            def getValue():
                data = self._adsVar.valueAsByteArray()
                res = unpack(int(self._adsVar.size()/calcsize(frt))*frt, data)
                return res[0]
            self._value = getValue
            self._children= []
        elif self.type[:5] == "ARRAY":
            self._value = lambda : "Available in array elements"
#             elementType =  self.type.split('OF ')[-1]
#             if elementType in self.__typeMapping.keys():
#                 frt = self.__typeMapping[elementType]
#                 data = self._adsVar.valueAsByteArray()
#                 res = unpack(int(self._adsVar.size()/calcsize(frt))*frt, data)
# #                 print '\t', res
#                 return ','.join([str(x) for x in res])
#             else:
#                 return "Not available"
        else:
            self._value = lambda : "Not available"
        
    def __createChildren(self):
        '''
        Create the list of children
        '''
        if (self.type not in self.__typeMapping.keys() 
            and not (self.type in self.__typeIgnore) 
            and not self.type[:6] == "STRING") :
            dt = self._plc.dataTypes()[self.type]
            if (dt.name()[:12] == 'REFERENCE TO'):      # If dataType is a reference to another type
                dt = self._plc.dataTypes()[dt.name()[13:]]
            adsChildren = self._adsVar.children(dt)
            # We need self._children not to be None to avoid recursive call
            self._children = []
            [self.__class__(self._plc, x, self) for x in adsChildren]
#             for x in self._children:
#                 print "\t", x.name, '\t', x.type
        else:
            self._children = []
#         if False  and self.type[:5] == "ARRAY":
#             minIdx = self.type[7:].split('..')[0]
#             maxIdx = self.type.split('..')[1].split(']')[0]
#             print self.type, minIdx, maxIdx
#             self._children = [self.__class__(self.plc, None, None) for i in range(int(minIdx), int(maxIdx))]
#         else :
#             self._children = [] 

    
    # Methods for treeview      
    def childCount(self):
        return len(self.children)
    
    def child(self, row):
        return self.children[row]
    
    def parent(self):
        return self.parent

    def row(self):
        if self.parent:
            return self.parent.children.index(self)

        return 0





