from struct import unpack, calcsize
from collections import OrderedDict

class Variable(object):
    
    __typeMapping = {"BOOL":b'?',         
               "SINT":b'b',               "BYTE":b'B', 
               "INT":b'h',                "WORD":b'H', "UINT":b'H',
               "DINT":b'i',               "DWORD":b'I', "UDINT":b'L',       "PVOID":b'L', 
               "LINT":b'q',               "ULINT":b'Q',
               "REAL":b'f',
               "LREAL":b'd', 
                "TIME":b'I'
               }
    __typeIgnore = ["OTCID"]
    
    
    @classmethod
    def getVariablesDeclaration(cls, plc, rootName):
        plc.queryVariablesDeclaration()
        adsVariables = plc.variables()
        plcDataType = plc.dataTypes()
        rootItem = cls(plcDataType, None, None, rootName)
        nDot = 0
        variables = {}
        while (len(variables) < len(adsVariables) and nDot < 2):
            for var in adsVariables:
                varName = var.name()
                if varName.count('.') == nDot:
                    if nDot == 0:
                        parent = rootItem
                    else :
                        parentName = varName.rsplit('.', 1)[0]
                        try:
                            parent = variables[parentName]
                        except KeyError as e:
                            if nDot == 1 :      # Create first level object
                                parent = cls(plcDataType, None, rootItem, parentName)
                                variables[parentName] = parent
                            else:
                                raise e
                    variables[varName] = cls(plcDataType, var, parent)
            nDot += 1
        return variables.values(), rootItem
        
    def name(self, *args, **kwargs):
        return self._name

    def fullName(self, *args, **kwargs):
        return self._fullName

    def comment(self, *args, **kwargs):
        return self._comment
    
    def value(self, update = False, *args, **kwargs):
        res = self._valueGetter()
        self._value = res
        return self._value
    
    def type(self, *args, **kwargs):
        return self._type
    
    def group(self, *args, **kwargs):
        if self._adsVar is not None:
            return hex(self._adsVar.group())
        else:
            return None
    
    def offset(self, *args, **kwargs):
        if self._adsVar is not None:
            return hex(self._adsVar.offset())
        else:
            return None
    
    def typeFormat(self, *args, **kwargs):
        if self._frt is None:
            childType = [x._frt for x in self.children()]
            if None in childType:
                return None
            frt = ''.join(childType)
            if calcsize(frt) == self.size:
                self._frt = frt
            elif self.size > 0:
                print self.name(), "\t/", self._type, "\t/", frt, "/", calcsize(frt), self.size
                self._frt = frt
            else :
                pass
        return self._frt
    
    def isPersistent(self, *args, **kwargs):
        return self._isPersistent
    
    def children(self):
        if self._children is None:
            self.__createChildren()
        return self._children
    
    def getPersistentChildren(self, maxDepth):
        res = [x for x in self.children() if x.isPersistent()]
        if maxDepth > 0:
            [res.extend(x.getPersistentChildren(maxDepth-1)) for x in self.children()]
        return res
    
    def getFilteredChildren(self, filterFunction, maxDepth):
        res = [x for x in self.children() if filterFunction(x)]
        if maxDepth > 0:
            [res.extend(x.getFilteredChildren(filterFunction, maxDepth-1)) for x in self.children()]
        return res
    
    def getChildrenValue(self):
        if self.childCount() == 0:
            return self.value
        return OrderedDict((x.name(), x.getChildrenValue()) for x in self.children())   # We want an OrderedDict to have the same order than in the PLC
              
    def __init__(self, plcDataType, adsVar = None, parent = None, name = None):
        self._plcDataType = plcDataType          
        self.parent = None          # it is set by addChild method
        self._name = None
        self._fullName = None
        self._comment = None
        self._value = None
        self._valueGetter = lambda : None
        self._type = None
        self._isPersistent = False
        self._frt = None            # format of the data
        self.size = None            # size of the data
        
        self.__setAdsVar(adsVar)
        if name is not None:
            self._name = name
            self._fullName = name
        if parent is not None:
            parent.addChild(self)
            
    def addChild(self, child):
        if child.parent is not None:
            raise ValueError("%s as already a parent" %child.name())
        child.parent = self
        self.children().append(child)
        self.__createChildAttribut(child)
        
    def removeChild(self, child):
        self._children.remove(child)
        
    def updateChildren(self):
        if self._adsVar is not None:    # We have no way to create the children if we no adsVar
            self._children = None
            self.children()
        else:                           # if we have no adsVar, then update all our children children
            [child.updateChildren() for child in self._children]
            
    def __setAdsVar(self, adsVar):
        '''
        Get attributs from Ads variable or use default value
        :param adsVar:
        '''
        self._adsVar = adsVar
        if adsVar is not None:
            self._children = None
            self._comment = self._adsVar.comment()
            self._fullName = self._adsVar.name()
            self._name = self._fullName.rsplit('.')[-1]
            self.__createAdsVarLink()
            self._isPersistent = self._adsVar.isPersistent()
        else:
            self._children = []

        
    def __createAdsVarLink(self):
        '''
        Create function to get values from adsVariable
        '''
        self._type = self._adsVar.type()
        self.size = self._adsVar.size()
        
        # Check the datatype
        try :
            dt = self._plcDataType[self._type]
        except KeyError as e:
            pass
        else:
            dtType = dt.type()
            if dtType in self.__typeMapping.keys():
                if (dt.nSubItems() == 0 ):  # type is just an enum
                    self._type = dtType
                else:                       # case of array of base data type
                    self._frt = dt.nSubItems()*self.__typeMapping[dtType]
#             else:
#                 print dt.name(), "  /  ", dt.type(), dt.nSubItems()
                    
        if self._type in self.__typeMapping.keys():
            self._frt = self.__typeMapping[self._type]
            def getValue():
                data = self._adsVar.valueAsByteArray()
                res = unpack(self._frt, data)
                return res[0]
            self._valueGetter = getValue
            self._children= []
        elif self._type[:5] == "ARRAY":
            self._value = "..."
        elif self._type[:6] == "STRING" or self._type == "Tc2_System.T_MaxString":
            self._frt = self._adsVar.size()*b'c'
            def getValue():
                data = self._adsVar.valueAsByteArray()
                return data.split('\x00')[0]
            self._valueGetter = getValue
            self._children= []
        else:
            self._frt = None
            self._value = "..."
        

    def __createChildAttribut(self, child):
        if not hasattr(self, child.name()):          
            setattr(self, child.name().replace(']', '').replace('[', '').replace(',', '_').replace(':', '_').replace('.', '_'), child)

    def __createChildren(self):
        '''
        Create the list of children
        '''
        if self.__hasAdsChildren():
            try :
                dt = self._plcDataType[self._type]
            except KeyError as e:
                size = self._adsVar.size() if self._adsVar is not None else 'x'
                print "Cannot create children for '" + self._fullName +"' of size " +str(size)+  " and type '"+ self._type +"'"
                self._children = []
                return
            if (dt.name()[:12] == 'REFERENCE TO'):      # If dataType is a reference to another type
                print self._fullName
#                 dt = self._plcDataType[dt.name()[13:]]
            adsChildren = self._adsVar.children(dt)
            # We need self._children not to be None to avoid recursive call
            self._children = []
            [self.__class__(self._plcDataType, x, self) for x in adsChildren]
            
            # If self._comment is empty, look for a 'Description' field in children.
            if (len(self._comment) == 0):
                try :
                    descriptionVar = (x for x in self.children() if x.name() == "Description").next()
                    self._comment = "Description : " + descriptionVar.value()
                except StopIteration:
                    pass
            # Add attributes to have completion in the console
            for child in self._children:
                self.__createChildAttribut(child)
        else:
            self._children = []

    def __hasAdsChildren(self):
        if self._adsVar is not None and self._adsVar.size() == 0:
            return False
        elementType = self._type
        return (elementType not in self.__typeMapping.keys() 
                and not (elementType in self.__typeIgnore) 
                and not elementType[:6] == "STRING") 
    
    # Methods for treeview      
    def childCount(self):
        return len(self.children())
    
    def child(self, row):
        return self.children()[row]

    def row(self):
        if self.parent:
            return self.parent.children().index(self)

        return 0

    def __repr__(self, *args, **kwargs):
        return object.__repr__(self, *args, **kwargs) + " : '" + self.name() + "'"


