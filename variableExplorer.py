from PySide import QtGui

import ads
from adsVariable import Variable
from variableTreeModel import VariableTreeModel


if __name__ == '__main__':

    import sys

    addr =  [192, 168, 100, 49, 1, 1]   # simu
    # addr =  [192, 168, 100, 109, 1, 1]     # davy
    # addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
    # addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546
    port = 851
    
    plc = ads.PLC(addr, port)
    variables, rootItem = Variable.getVariablesDeclaration(plc)

    app = QtGui.QApplication(sys.argv)
#     mainWindow = QtGui.QMainWindow()

    model = VariableTreeModel(rootItem)

    view = QtGui.QTreeView()
    view.setModel(model)
    view.setWindowTitle("Variable explorer")
    view.setColumnWidth(0, 500)
    view.setColumnWidth(1, 500)
    view.setColumnWidth(2, 200)
    view.setColumnWidth(3, 50)
    view.setColumnWidth(4, 500)
    view.resize(2000, 1500)
    
    view.show()
    
    sys.exit(app.exec_())
