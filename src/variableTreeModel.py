from PySide import QtCore



class VariableTreeModel(QtCore.QAbstractItemModel):

    
    def __init__(self, rootItem, parent=None):
        super(VariableTreeModel, self).__init__(parent)
        self.columnsName = [("Name", "name", 350), ("Type", "type", 500), ("Value", "value", 70), 
                            ("Persistent" , "isPersistent", 70),
                            ("Group", "group", 90), ("Offset", "offset", 110), ("Format", "typeFormat", 100),
                                        ("Comment", "comment", 400), ("Full name", "fullName", 500)]
        self.rootItem = rootItem
    
    def getColumnsDefaultWidth(self):
        return [x[2] for x in self.columnsName]
        
    def columnCount(self, parent):
        return len(self.columnsName)
        if parent.isValid():
            return parent.internalPointer().columnCount()
        else:
            return len(self.columnsName)


    def rowCount(self, parent):
        if parent.column() > 0:
            return 0

        if not parent.isValid():
            parentItem = self.rootItem
        else:
            parentItem = parent.internalPointer()

        return parentItem.childCount()
    
    
    def index(self, row, column, parent):
        if not self.hasIndex(row, column, parent):
            return QtCore.QModelIndex()

        if not parent.isValid():
            parentItem = self.rootItem
        else:
            parentItem = parent.internalPointer()

        childItem = parentItem.child(row)
        if childItem:
            return self.createIndex(row, column, childItem)
        else:
            return QtCore.QModelIndex()
        
        
    def parent(self, index):
        if not index.isValid():
            return QtCore.QModelIndex()

        childItem = index.internalPointer()
        parentItem = childItem.parent

        if parentItem == self.rootItem:
            return QtCore.QModelIndex()

        return self.createIndex(parentItem.row(), 0, parentItem)


    def headerData(self, section, orientation, role):
        if orientation == QtCore.Qt.Horizontal and role == QtCore.Qt.DisplayRole:
            return self.columnsName[section][0]
        return None

    def data(self, index, role):
        if not index.isValid():
            return None
        
#         if role == QtCore.Qt.CheckStateRole:
#             item = index.internalPointer()
#             prop = self.columnsName[index.column()][1]
#             value = getattr(item, prop)
#             if isinstance(value, bool):
#                 if value:
#                     return QtCore.Qt.Checked
#                 else:
#                     return QtCore.Qt.Unchecked
        
        if role != QtCore.Qt.DisplayRole:
            return None

        item = index.internalPointer()
        prop = self.columnsName[index.column()][1]
        value = getattr(item, prop)(update = True)
#         if isinstance(value, bool):
#             return None
        return value
    
