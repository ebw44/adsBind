from PySide import QtCore, QtGui

import ads
from adsVariable import Variable
from variableTreeModel import VariableTreeModel


class VariableExplorer(QtGui.QMainWindow):
    
    def __init__(self, plc):
        super(VariableExplorer, self).__init__()
        self.__createTreeWidgets(plc)
        self.__createConsole()
        self.setWindowTitle("Variable explorer")
        self.resize(2000, 1500)

    
    def __createTreeWidgets(self, plc):
        self.variables, rootItem = Variable.getVariablesDeclaration(plc)
        model = VariableTreeModel(rootItem)
        self.treeView = QtGui.QTreeView(self)
        self.treeView.setModel(model)
        self.treeView.setColumnWidth(0, 500)
        self.treeView.setColumnWidth(1, 500)
        self.treeView.setColumnWidth(2, 200)
        self.treeView.setColumnWidth(3, 50)
        self.treeView.setColumnWidth(4, 500)
        self.treeView.setContextMenuPolicy(QtCore.Qt.CustomContextMenu)
        self.treeView.setSelectionBehavior(QtGui.QAbstractItemView.SelectionBehavior.SelectItems)
        self.treeView.customContextMenuRequested.connect(self._treeViewContext)
        self.setCentralWidget(self.treeView)
        
    def __createConsole(self):   
        from qtconsole.rich_jupyter_widget import RichJupyterWidget
        from qtconsole.inprocess import QtInProcessKernelManager
        # Create an in-process kernel
        kernel_manager = QtInProcessKernelManager()
        kernel_manager.start_kernel(show_banner=False)
        kernel = kernel_manager.kernel
        kernel.gui = 'qt4'
        
        ns = {"main":self, "dt": plc.dataTypes(), "v": self.variables}
        kernel.shell.push(ns)
        kernel_client = kernel_manager.client()
        kernel_client.start_channels()
    
        ipython_widget = RichJupyterWidget()
        ipython_widget.kernel_manager = kernel_manager
        ipython_widget.kernel_client = kernel_client
        consoleDock = QtGui.QDockWidget("Console", self)
        self.addDockWidget(QtCore.Qt.DockWidgetArea.BottomDockWidgetArea, consoleDock)
        consoleDock.setWidget(ipython_widget)
        
    def _treeViewContext(self, position):
        indexes = self.treeView.selectedIndexes()
        if len(indexes) > 0:
            level = 0
            index = indexes[0]
            while index.parent().isValid():
                index = index.parent()
                level += 1

        menu = QtGui.QMenu()
        copyAction = menu.addAction(self.tr("Copy"))
        
        index = indexes[0]
        action = menu.exec_(self.treeView.viewport().mapToGlobal(position))
        if action == copyAction:
            stringToCopy = str(index.data())
            QtGui.QApplication.clipboard().setText(stringToCopy)              
    

def createPLC():
    addr =  [192, 168, 100, 49, 1, 1]   # simu
    # addr =  [192, 168, 100, 109, 1, 1]     # davy
#     addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
    # addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546
    port = 851
    
    return ads.PLC(addr, port)

def profile():
    plc = createPLC()
    variables, rootItem = Variable.getVariablesDeclaration(plc)
    prs = rootItem.getPersistentChildren(2)
    res = {x.fullName : x.getChildrenValue() for x in prs}
    return res

if __name__ == "__main__":

    import sys
    
    plc = createPLC()

    app = QtGui.QApplication(sys.argv)
    mainWindow = VariableExplorer(plc)
    mainWindow.show()

    # TODO: understand why the qtconsole (or the kernel) prevent the destruction of plc
    res = app.exec_()
    del(plc)
    sys.exit(res)
