import os
from PyQt6.QtWidgets import (
    QMessageBox,QWidget, QVBoxLayout, QPushButton, QFileDialog, QLabel
)
from PyQt6.QtCore import Qt

from gui.widgets.styles import TITLE_STYLE


class FileSelectScreen(QWidget):
    def __init__(self, app):
        super().__init__()
        self.app = app
        self.analysis_type = None
        self.selected_files = []

        layout = QVBoxLayout()
        layout.setAlignment(Qt.AlignmentFlag.AlignCenter)

        self.label = QLabel("Select files")
        self.label.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self.label.setStyleSheet(TITLE_STYLE)

        self.select_btn = QPushButton("Select Directory")
        self.select_btn.clicked.connect(self.open_dialog)

        self.next_btn = QPushButton("Continue")
        self.next_btn.clicked.connect(self.continue_next)

        self.back_btn = QPushButton("Back")
        self.back_btn.clicked.connect(self.app.go_to_home)

        self.label.setFixedHeight(80)
        self.label.setWordWrap(True)
        layout.addWidget(self.label, alignment=Qt.AlignmentFlag.AlignCenter)
        
        for w in [self.select_btn, self.next_btn, self.back_btn]:
            w.setFixedSize(250, 80)
            layout.addWidget(w, alignment=Qt.AlignmentFlag.AlignCenter)

        self.setLayout(layout)

    def set_analysis_type(self, analysis_type):
        self.analysis_type = analysis_type
        self.selected_files = []
        self.label.setText("Select Dataset Directory and Press Continue")

    def open_dialog(self):
        dir_path = None
        
        if self.analysis_type == "flow":
            dir_path = QFileDialog.getExistingDirectory(
                self,
                "Select Flow Binaries Directory"
            )
        elif self.analysis_type == "window":
            dir_path = QFileDialog.getExistingDirectory(
                self,
                "Select Output Root Directory (Containing Window Binaries Directory and schema.json)"
            )

        if dir_path:
            self.selected_files = [dir_path]
            self.label.setText(f"Selected: {dir_path}")
            
    def continue_next(self):
        if not self.selected_files:
            QMessageBox.warning(self, "Error", "Please select at least one directory.")
            return

        valid_files = [f for f in self.selected_files if os.path.exists(f)]

        if not valid_files:
            QMessageBox.warning(self, "Error", "Selected files no longer exist.")
            return

        if self.analysis_type == "flow":
            self.app.go_to_flow(valid_files)
        elif self.analysis_type == "window":
            self.app.go_to_window(valid_files)
        else:
            raise ValueError("Analysis type undefined")
        
