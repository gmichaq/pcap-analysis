# flow_screen.py
from PyQt6.QtWidgets import (
    QWidget, QVBoxLayout, QHBoxLayout,
    QComboBox, QPushButton, QCheckBox,
    QGroupBox, QLabel, QProgressBar
)
from PyQt6.QtCore import QThreadPool
from pathlib import Path

from data.flow_data_model import FlowDataModel
from worker.worker import Worker
from plot.flow_plot import FlowPlot


class FlowScreen(QWidget):

    METRIC_LABEL_TO_NAME = {
        "Bytes": "bytes",
        "Packets": "packets",
        "Duration": "duration",
        "IAT Mean": "iat_mean",
        "IAT Variance": "iat_var"
    }
    
    def __init__(self, app):
        super().__init__()
        self.app = app

        self.model = FlowDataModel()
        self.plot = FlowPlot()
        self.threadpool = QThreadPool()
        self.current_metric = None
        self.request_id = 0

        self._build_ui()

    def _build_ui(self):
        self.layout = QVBoxLayout(self)

        # Metric selection
        metric_row = QHBoxLayout()
        metric_label = QLabel("Metric:")
        self.metric_selector = QComboBox()
        self.metric_selector.addItems(self.METRIC_LABEL_TO_NAME.keys())
        self.metric_selector.currentTextChanged.connect(self.update_plot)
        metric_row.addWidget(metric_label)
        metric_row.addWidget(self.metric_selector)

        # Plot type selection
        plot_type_row = QHBoxLayout()
        plot_type_label = QLabel("Plot Type:")
        self.plot_type_selector = QComboBox()
        self.plot_type_selector.addItems(["CCDF", "CDF"])
        self.plot_type_selector.currentTextChanged.connect(self.update_plot)
        plot_type_row.addWidget(plot_type_label)
        plot_type_row.addWidget(self.plot_type_selector)

        left_layout = QVBoxLayout()
        left_layout.addLayout(metric_row)
        left_layout.addLayout(plot_type_row)

        # Fit group + checkboxes
        self.cb_pareto = QCheckBox("Pareto")
        self.cb_lognormal = QCheckBox("Log-Normal")
        self.cbs = [
            self.cb_pareto,
            self.cb_lognormal
        ]

        self.cb_pareto.stateChanged.connect(self.update_plot)
        self.cb_lognormal.stateChanged.connect(self.update_plot)

        fit_layout = QVBoxLayout()
        fit_layout.addWidget(self.cb_pareto)
        fit_layout.addWidget(self.cb_lognormal)

        self.fit_group = QGroupBox("Fit Options")
        self.fit_group.setLayout(fit_layout)

        # Top bar layout
        top_bar = QHBoxLayout()
        top_bar.addLayout(left_layout)
        top_bar.addWidget(self.fit_group)
        self.layout.addLayout(top_bar)

        # Plot widget
        self.layout.addWidget(self.plot)

        # Progress
        self.progress = QProgressBar()
        self.progress.setRange(0, 100)
        self.status_label = QLabel("Idle")
        self.layout.addWidget(self.progress)
        self.layout.addWidget(self.status_label)

        # Back button
        back_btn = QPushButton("Back")
        back_btn.clicked.connect(self.go_back)
        self.layout.addWidget(back_btn)
        
    def load_files(self, paths):
        if not paths:
            return

        root = Path(paths[0])
        if not root.exists():
            return

        self.plot.clear_caches()
        self.plot.clear()
        
        worker = Worker(self.model.load_directory, root)
        self._connect_worker(worker)

        worker.signals.finished.connect(self.update_plot)

        self.threadpool.start(worker)

    def update_plot(self):
        self.request_id += 1
        rid = self.request_id
        
        metric = self.METRIC_LABEL_TO_NAME[self.metric_selector.currentText()]
        if metric != self.current_metric:
            for cb in self.cbs:
                cb.setChecked(False)

        self.current_metric = metric
        
        worker = Worker(self.model.compute_histogram, metric)
        self._connect_worker(worker)
        worker.signals.finished.connect(
            lambda _: self.on_hist_ready(rid, metric)
        )

        self.threadpool.start(worker)

    def on_hist_ready(self, rid, metric):
        self.progress.reset()
        self.status_label.setText("Idle")

        if rid != self.request_id:
            return

        if metric != self.METRIC_LABEL_TO_NAME[self.metric_selector.currentText()]:
            return

        self.plot.plot_histogram(
            metric,
            self.model.get_bins(metric),
            self.model.get_hist(metric),
            self.plot_type_selector.currentText()
        )

        if metric in ["bytes", "packets"]:
            self.launch_fit_workers(rid, metric)
        else:
            for cb in self.cbs:
                cb.setChecked(False)

    def launch_fit_workers(self, rid, metric):
        for cb in self.cbs:
            if cb.isChecked():
                fit_type = cb.text()
                w = Worker(self.model.fit, metric, fit_type)
                self._connect_worker(w)
                w.signals.finished.connect(
                    lambda _, ft=fit_type: self.on_fit_ready(rid, metric, ft)
                )
                self.threadpool.start(w)

    def on_fit_ready(self, rid, metric, fit_type):
        self.progress.reset()
        self.status_label.setText("Idle")
        
        if rid != self.request_id:
            return

        if metric != self.METRIC_LABEL_TO_NAME[self.metric_selector.currentText()]:
            return

        bins = self.model.get_bins(metric)
        fit = self.model.get_fit(metric, fit_type)

        self.plot.overlay_fit(metric, bins, fit, fit_type)

    def on_worker_error(self, msg):
        print("Worker exception:", msg)

    def go_back(self):
        self.app.go_to_file_select("flow")

    def _connect_worker(self, worker):
        worker.signals.progress.connect(self.progress.setValue)
        worker.signals.message.connect(self.status_label.setText)
        worker.signals.error.connect(self.on_worker_error)

    def _set_ui_enabled(self, state):
        self.metric_selector.setEnabled(state)
        self.fit_group.setEnabled(state)
        self.plot_type_selector.setEnabled(state)
        
