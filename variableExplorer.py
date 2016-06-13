from PySide import QtCore, QtGui
from PySide.QtCore import Signal, Slot
import sys

import ads
from adsVariable import Variable
from variableTreeModel import VariableTreeModel


class GenericWorker(QtCore.QObject):

    def __init__(self, *args, **kwargs):
        super(GenericWorker, self).__init__()
        self.functions = []
        self.args = args
        self.kwargs = kwargs
    
    def addFunction(self, f):
        self.functions.append(f)
        
    def removeFunction(self, f):
        self.functions.remove(f)

    def onTimeout(self, *args, **kwargs):
        [f() for f in self.functions]
        

class VariableExplorer(QtGui.QMainWindow):
    timeOutSignal = Signal()
    
    @staticmethod
    def __plcName(plc):
        return '.'.join((str(x) for x in plc.AmsNetId())) + ':' + str(plc.AmsPort())
             
    
    def __init__(self, plcs):
        self.threadPool = []
        self.plcs = plcs
        self._persistentSearchDepth = 1              # just look into the first level
        super(VariableExplorer, self).__init__()
        self.__createTreeWidgets(plcs)
        if sys.gettrace() is None:       # Do not create the console if in debug mode in order to get completion in pydev debug console
            self.__createConsole()
        self.__createBars()
        self.setWindowTitle("Variable explorer " + self.__plcName(self.plcs[0]))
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
        

    def __removePLC(self, errors):
        if len(errors) < len(self.plcs):
            for i in errors:
#                 widget = QtGui.QMessageBox()
                res = QtGui.QMessageBox.warning(self, "ADS status", 
                    "PLC :" + self.__plcName(self.plcs[i]) + " is not running.\nShould we remove it ?", 
                    QtGui.QMessageBox.Yes | QtGui.QMessageBox.No)
                if res is QtGui.QMessageBox.Yes:
                    self.plcs.pop(i)
                    self.rootItem.removeChild(self.rootItem.child(i))
                    self.persistentRoot.removeChild(self.persistentRoot.child(i))
#                     self.statusBar().removePermanentWid(self._plcStatusIcons[i]
                    self._plcStatusIcons.pop(i)
                    self.worker.removeFunction(self.worker.functions[i])
        else:
            widget = QtGui.QMessageBox()
            widget.setWindowTitle("ADS status")
            widget.setText("No PLC is running")
            widget.setWindowModality(QtCore.Qt.NonModal)  
            widget.show()
#             QtGui.QMessageBox.warning(self, "ADS status", "No PLC is running", QtGui.QMessageBox.Ok)

    def __updatePLCStatus(self):
        status = [(plc.adsState(), plc.deviceState(), plc.lastErrorCode()) for plc in self.plcs]
        errors = []
        for i, s in enumerate(status):
            self._plcStatusIcons[i].graphicsEffect().setStrength(1)
            if s[2] == 6 :            # port not found so probably in config mode
                self._plcStatusIcons[i].graphicsEffect().setColor(QtGui.QColor('blue'))
                self._plcStatusIcons[i].setToolTip(self.__plcName(self.plcs[i]) + str(s))
                errors.append(i)                
            elif s[0] == 5 and s[1] == 0 and s[2] == 0 :
                self._plcStatusIcons[i].graphicsEffect().setColor(QtGui.QColor('green'))
                self._plcStatusIcons[i].setToolTip(self.__plcName(self.plcs[i]))
            elif s[0] == 6 and s[1] == 0 and s[2] == 0 :
                self._plcStatusIcons[i].graphicsEffect().setColor(QtGui.QColor('silver'))
                self._plcStatusIcons[i].setToolTip(self.__plcName(self.plcs[i]))
                self._plcStatusIcons[i].graphicsEffect().setStrength(1)
            else:                     # error
                self._plcStatusIcons[i].graphicsEffect().setColor(QtGui.QColor('red'))
                self._plcStatusIcons[i].setToolTip(self.__plcName(self.plcs[i]) + str(s))
                errors.append(i)                
        if len(errors) > 0:
            self.__removePLC(errors)
                
        
    def __createSignals(self):
        QtCore.QObject.connect(self.__persistenFilterAction, QtCore.SIGNAL(("triggered(bool)")), self.filterSwitch)
        
        # Regular check of plc status
        my_thread = QtCore.QThread()
        timer = QtCore.QTimer()
        worker = GenericWorker()
        [worker.addFunction(plc.status) for plc in self.plcs]
        timer = QtCore.QTimer(self)
        timer.timeout.connect(worker.onTimeout)
        timer.timeout.connect(self.__updatePLCStatus)
        timer.start(2000)
#         timer.moveToThread(my_thread)        # not necessary
        worker.moveToThread(my_thread)
        my_thread.start()
        self.timer = timer
        self.threadPool.append(my_thread)
        self.worker = worker              # If we don't have it as an attribute it doesn't work 
        
    def __createBars(self):
        # TODO: Status bar
        self.statusBar().showMessage('Ready')
        self.progressBar = QtGui.QProgressBar()
        self.statusBar().addPermanentWidget(self.progressBar)
        # Create icons for the status of the plcs
        self._plcStatusIcons = [QtGui.QLabel() for plc in self.plcs]
        self._plcStatusEffects = [QtGui.QGraphicsColorizeEffect() for plc in self.plcs]     # Needs to be an attribute of the class or it gets destroy
        [x.setToolTip(self.__plcName(plc)) for x, plc in zip(self._plcStatusIcons, self.plcs)]
        [x.setPixmap(self.style().standardPixmap(QtGui.QStyle.SP_DialogNoButton)) for x in self._plcStatusIcons]
        [self.statusBar().addPermanentWidget(x) for x in self._plcStatusIcons]
        [x.setGraphicsEffect(e) for x, e in zip(self._plcStatusIcons, self._plcStatusEffects)]
        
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
        
    
    def __createTreeWidgets(self, plcs):
        self.rootItem = Variable(None, None, None, "RootItem")
        self.persistentRoot = Variable(None, None, None, "RootItem")
        self.variables = []
        for plc in plcs:
            rootName = "plc_" + self.__plcName(plc)         # we cannot have the name start by a number as we want to use it as attribute
            variables, rootItem = Variable.getVariablesDeclaration(plc, rootName)
            # create a tree model for the persistent variables
            persistentVar = rootItem.getPersistentChildren(self._persistentSearchDepth)
            persistentRoot = Variable(plc.dataTypes(), None, None, rootName + " Persistent")
            # we need to do a copy of the first level persistant variables.
            # NB: we don't create commun parent like in Variable.getVariablesDeclaration. But we should if there is lot of persistent variables
            [Variable(plc.dataTypes(), child._adsVar, persistentRoot) for child in persistentVar]
            self.rootItem.addChild(rootItem)
            self.persistentRoot.addChild(persistentRoot)
            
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

        index = indexes[0]
        menu = QtGui.QMenu()
        copyAction = menu.addAction(self.tr("Copy"))
        updateChildrenAction = None
        if index.column() == 0:
            updateChildrenAction = menu.addAction(self.tr("Update Children"))
        
        
        action = menu.exec_(self.treeView.viewport().mapToGlobal(position))
        if action == copyAction:
            stringToCopy = str(index.data())
            QtGui.QApplication.clipboard().setText(stringToCopy)
        elif action == updateChildrenAction:
            index.internalPointer().updateChildren()
            
            
    def closeEvent(self, event):
        self.timer.stop()                                       # stop the timer
        [thread.terminate() for thread in self.threadPool]      # stop the threads
        [thread.wait() for thread in self.threadPool]           # wait for all the threads to finish
        # TODO: investigate why we need (and sometime we don't) this manual del.
#         for plc in self.plcs:
#             del plc
#         del(self.plcs)
        event.accept()         
    

def createPLC():
    addr =  [192, 168, 100, 49, 1, 1]   # simu
#     addr =  [192, 168, 100, 109, 1, 1]     # davy
#     addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff 31
    addr =  [192, 168, 11, 32, 1, 1]     # Beckhoff 32 CX-0C0546
    ports = [851, 852, 853]
#     ports = [851, 852]
#     ports = [851]
    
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
