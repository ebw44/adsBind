from PySide import QtGui

from adsVariable import Variable
from variableTreeModel import VariableTreeModel


if __name__ == '__main__':

    import sys

    variables, rootItem = Variable.getVariablesDeclaration()

    app = QtGui.QApplication(sys.argv)
#     mainWindow = QtGui.QMainWindow()

    model = VariableTreeModel(rootItem)

    view = QtGui.QTreeView()
    view.setModel(model)
    view.setWindowTitle("Variable explorer")
    view.setColumnWidth(0, 500)
    view.setColumnWidth(1, 500)
    view.setColumnWidth(2, 200)
    view.setColumnWidth(3, 500)
    view.resize(2000, 1500)
    
    view.show()
    
    sys.exit(app.exec_())
