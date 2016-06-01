from PySide import QtGui

from adsVariable import Variable
from variableTreeModel import TreeModel, VariableTreeModel


if __name__ == '__main__':

    import sys

    variables, rootItem = Variable.getVariablesDeclaration()

    app = QtGui.QApplication(sys.argv)

    model = TreeModel(None)
    model = VariableTreeModel(rootItem)

    view = QtGui.QTreeView()
    view.setModel(model)
    view.setWindowTitle("Variable explore")
    view.show()
    sys.exit(app.exec_())
