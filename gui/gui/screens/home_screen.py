from PyQt6.QtWidgets import QWidget, QVBoxLayout, QPushButton, QLabel
from PyQt6.QtCore import Qt

from gui.widgets.styles import TITLE_STYLE

class HomeScreen(QWidget):
    def __init__(self, app):
        super().__init__()
        self.app = app

        layout = QVBoxLayout()
        layout.setAlignment(Qt.AlignmentFlag.AlignCenter)

        title = QLabel("Choose analysis type")
        title.setAlignment(Qt.AlignmentFlag.AlignCenter)
        title.setStyleSheet(TITLE_STYLE)

        layout.addWidget(title)

        self.add_button(layout, "Flow Analysis", "flow")
        self.add_button(layout, "Time Series Analysis", "window")

        self.setLayout(layout)

    def add_button(self, layout, text, analysis_type):
        btn = QPushButton(text)
        btn.setFixedSize(250, 80)  # roughly 3:1 ratio
        btn.clicked.connect(lambda: self.app.go_to_file_select(analysis_type))

        layout.addWidget(btn, alignment=Qt.AlignmentFlag.AlignCenter)
