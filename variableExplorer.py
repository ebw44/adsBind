from PySide import QtCore, QtGui

import ads
from adsVariable import Variable
from variableTreeModel import VariableTreeModel


class VariableExplorer(QtGui.QMainWindow):
    
    def __init__(self, plcs):
        self.plcs = plcs
        self._persistentSearchDepth = 1              # just look into the first level
        super(VariableExplorer, self).__init__()
        [self.__createTreeWidgets(plc) for plc in self.plcs]
        self.__createConsole()              # NB: We need to comment this line to get completion in pydev debug console
        self.__createBars()
        self.setWindowTitle("Variable explorer " + '.'.join((str(x) for x in self.plcs[0].AmsNetId())))
        # Try to setup the size from the treeview prop
        colWidths = [self.treeView.columnWidth(i) for i in range(self.treeView.model().columnCount(None))]
        self.resize(min(2500, sum(colWidths)+35), 1500)
        self.__createSignals()

    def filterSwitch(self, checked):
        if checked:
            self.treeView.setModel(self.__persistentTreeModel)
            self.statusBar().showMessage("Search for persistent variable only until depth level " + str(self._persistentSearchDepth))
        else:
            self.treeView.setModel(self.__treeModel)
            self.statusBar().showMessage('Ready')
    
    def filterPersistent(self):
        self.treeView.setModel(self.__persistentTreeModel)

    def noFilter(self):
        self.treeView.setModel(self.__treeModel)
        
    def __createSignals(self):
        QtCore.QObject.connect(self.__persistenFilterAction, QtCore.SIGNAL(("triggered(bool)")), self.filterSwitch)
        
    def __createBars(self):
        # TODO: Status bar
        self.statusBar().showMessage('Ready')
        
        # Actions
        exitAction = QtGui.QAction('&Exit', self)
        exitAction.setShortcut('Ctrl+Q')
        exitAction.setStatusTip('Exit application')
        exitAction.triggered.connect(self.close)
        self.__persistenFilterAction = QtGui.QAction('&Persistent', self)
        self.__persistenFilterAction.setCheckable(True)
        self.__persistenFilterAction.setChecked(False)
        
        # Menu bar
        menubar = self.menuBar()
        fileMenu = menubar.addMenu('&File')
        fileMenu.addAction(exitAction)
        
        # Tool bar
        self.toolbar = self.addToolBar('Toolbar')
        self.b = self.toolbar.addAction(self.__persistenFilterAction)
        self.a = self.__persistenFilterAction
        
    
    def __createTreeWidgets(self, plc):
        self.variables, self.rootItem = Variable.getVariablesDeclaration(plc)
        # create a tree model for the persistent variables
        self.persistentVar = self.rootItem.getPersistentChildren(self._persistentSearchDepth)
        self.persistentRoot = Variable(plc.dataTypes(), None, None, "PersistentRootItem")
        # we need to do a copy of the first level persistant variables.
        # NB: we don't create comment parent like in Variable.getVariablesDeclaration. But we should if there is lot of persistent variables
        [Variable(plc.dataTypes(), child._adsVar, self.persistentRoot) for child in self.persistentVar]
        self.__treeModel = VariableTreeModel(self.rootItem)
        self.__persistentTreeModel = VariableTreeModel(self.persistentRoot)
        
        self.treeView = QtGui.QTreeView(self)
        self.treeView.setModel(self.__treeModel)
        # get the default columns width fromt the tree model
        colWidth = self.__treeModel.getColumnsDefaultWidth()
        [self.treeView.setColumnWidth(i, w) for i, w in enumerate(colWidth)]
        self.treeView.setContextMenuPolicy(QtCore.Qt.CustomContextMenu)
        self.treeView.setSelectionBehavior(QtGui.QAbstractItemView.SelectionBehavior.SelectItems)
        self.treeView.customContextMenuRequested.connect(self._treeViewContext)
        self.setCentralWidget(self.treeView)
        
    def __createConsole(self):   
        from qtconsole.rich_jupyter_widget import RichJupyterWidget
        from qtconsole.inprocess import QtInProcessKernelManager
        # Create an in-process kernel
        kernel_manager = QtInProcessKernelManager()
#         kernel_manager.start_kernel(show_banner=False)
        kernel_manager.start_kernel(show_banner=True)
        kernel = kernel_manager.kernel
        kernel.gui = 'qt4'
        
        ns = {"MW":self, "DT": self.plcs[0].dataTypes(), "V": self.rootItem}
        kernel.shell.push(ns)
        kernel.shell.run_cell("from PySide import QtGui, QtCore")
        kernel.shell.run_cell("from collections import OrderedDict")
        kernel.shell.run_cell("from struct import unpack")
        kernel.shell.run_cell("import matplotlib.pyplot as plt")
        kernel.shell.run_cell("%matplotlib inline") 
        kernel_client = kernel_manager.client()
        kernel_client.start_channels()
    
        self.console = RichJupyterWidget()      # we can use font_size = 10 to change the font size.
        self.console.kernel_manager = kernel_manager
        self.console.kernel_client = kernel_client
        consoleDock = QtGui.QDockWidget("Console", self)
        self.addDockWidget(QtCore.Qt.DockWidgetArea.BottomDockWidgetArea, consoleDock)
        consoleDock.setWidget(self.console)
        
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
            
    def closeEvent(self, event):
        # TODO: investigate why we need this manual del.
        del(self.plcs)
        event.accept()         
    

def createPLC():
    addr =  [192, 168, 100, 49, 1, 1]   # simu
#     addr =  [192, 168, 100, 109, 1, 1]     # davy
#     addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
    addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546
    ports = [851]
    
    return [ads.PLC(addr, port) for port in ports]

def profile():
    plc = createPLC()
    variables, rootItem = Variable.getVariablesDeclaration(plc)
    prs = rootItem.getPersistentChildren(2)
    res = {x.fullName : x.getChildrenValue() for x in prs}
    return res

if __name__ == "__main__":

    import sys
    
    plcs = createPLC()

    app = QtGui.QApplication(sys.argv)
    # If we need/want to change the font. We could use a styleSheet
#     font = QtGui.QFont()
#     font.setFamily(font.defaultFamily())
#     app.setFont(font)

    mainWindow = VariableExplorer(plcs)
    mainWindow.show()

    # TODO: understand why the qtconsole (or the kernel) prevent the destruction of plc
    res = app.exec_()
    for plc in plcs:
        del(plc)
    sys.exit(res)
