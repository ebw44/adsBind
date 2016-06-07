from PySide import QtCore, QtGui

import ads
from adsVariable import Variable
from variableTreeModel import VariableTreeModel


class VariableExplorer(QtGui.QMainWindow):
    
    def __init__(self, plc):
        super(VariableExplorer, self).__init__()
        self.__createTreeWidgets(plc)
        self.__createConsole()
        self.resize(2000, 1500)

    
    def __createTreeWidgets(self, plc):
        self.variables, rootItem = Variable.getVariablesDeclaration(plc)
        model = VariableTreeModel(rootItem)
        view = QtGui.QTreeView(self)
        view.setModel(model)
        self.setWindowTitle("Variable explorer")
        view.setColumnWidth(0, 500)
        view.setColumnWidth(1, 500)
        view.setColumnWidth(2, 200)
        view.setColumnWidth(3, 50)
        view.setColumnWidth(4, 500)
        self.setCentralWidget(view)
        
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
        
    

if __name__ == "__main__":

    import sys

    addr =  [192, 168, 100, 49, 1, 1]   # simu
    # addr =  [192, 168, 100, 109, 1, 1]     # davy
    # addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
    # addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546
    port = 851
    
    plc = ads.PLC(addr, port)

    app = QtGui.QApplication(sys.argv)
    mainWindow = VariableExplorer(plc)
    mainWindow.show()
    
    # TODO: understand why the qtconsole (or the kernel) prevent the destruction of plc
    res = app.exec_()
    del(plc)
    sys.exit(res)
