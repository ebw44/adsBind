from PySide import QtGui

from adsVariable import Variable
from variableTreeModel import VariableTreeModel


if __name__ == '__main__':

    import sys

    variables, rootItem = Variable.getVariablesDeclaration()

    app = QtGui.QApplication(sys.argv)

    model = VariableTreeModel(rootItem)

    view = QtGui.QTreeView()
    view.setModel(model)
    view.setWindowTitle("Variable explorer")
    view.show()
    sys.exit(app.exec_())
