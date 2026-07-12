import sys
from PyQt6.QtWidgets import QApplication, QStackedWidget
import pyqtgraph as pg

from gui.screens.home_screen import HomeScreen
from gui.screens.file_select_screen import FileSelectScreen
from gui.screens.flow_screen import FlowScreen
from gui.screens.window_screen import WindowScreen


class TrafficApp:
    def __init__(self):
        self.qt_app = QApplication(sys.argv)

        pg.setConfigOption('background', 'w')
        pg.setConfigOption('foreground', 'k')
        
        self.stack = QStackedWidget()

        # Screens
        self.home = HomeScreen(self)
        self.file_select = FileSelectScreen(self)
        self.flow_screen = FlowScreen(self)
        self.window_screen = WindowScreen(self)

        self.stack.addWidget(self.home)
        self.stack.addWidget(self.file_select)
        self.stack.addWidget(self.flow_screen)
        self.stack.addWidget(self.window_screen)

        self.stack.setCurrentWidget(self.home)
        self.stack.resize(1000, 700)
        
    def run(self):
        self.stack.show()
        sys.exit(self.qt_app.exec())

    # Navigation helpers
    def go_to_home(self):
        self.stack.setCurrentWidget(self.home)

    def go_to_file_select(self, analysis_type):
        self.file_select.set_analysis_type(analysis_type)
        self.stack.setCurrentWidget(self.file_select)

    def go_to_flow(self, files):
        self.flow_screen.load_files(files)
        self.stack.setCurrentWidget(self.flow_screen)

    def go_to_window(self, files):
        self.window_screen.load_files(files)
        self.stack.setCurrentWidget(self.window_screen)

