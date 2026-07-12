# window_screen.py
import numpy as np
import pandas as pd
import pyqtgraph as pg
import json

from PyQt6.QtCore import QThreadPool
from PyQt6.QtWidgets import *
from pathlib import Path

from worker.worker import Worker


class WindowScreen(QWidget):

    WINDOW_DTYPE = np.dtype([
        ("window_id", np.uint64),
        ("ts",        np.uint64),
        ("bytes",     np.uint64),
        ("packets",   np.uint64),
        ("iat_mean",  np.float64),
        ("iat_var",   np.float64),
    ])

    LABEL_COLORS = [
        (0, 114, 189),
        (217, 83, 25),
        (237, 177, 32),
        (126, 47, 142),
        (119, 172, 48),
        (77, 190, 238),
        (162, 20, 47)
    ]

    METRIC_NAME_TO_LABEL = {
        "bps": "Bits/Second",
        "pps": "Packets/Second",
        "iat_mean": "IAT Mean",
        "iat_var": "IAT Variance",
        "bps PMR": "Bit rate PMR",
        "pps PMR": "Packet rate PMR",
        "load": "Link Utilization",
        "load peak": "Peak Link Utilization",
        "load PMR": "Link Utilizatin PMR"
    }

    METRIC_LABEL_TO_NAME = {
        label: name
        for name, label in METRIC_NAME_TO_LABEL.items()
    }

    def __init__(self, app):
        super().__init__()
        self.app = app

        self.data = {}
        self.current_metric = "bps"
        self.capacity_Gbps = 100
        self.depth_per_label = {}

        self.threadpool = QThreadPool()
        
        self._build_ui()

    # ---------------- UI ---------------- #

    def _build_ui(self):
        layout = QVBoxLayout()
        controls = QHBoxLayout()

        self.mode_box = QComboBox()
        self.mode_box.addItems(["Time Series", "Rolling Window"])
        self.mode_box.currentTextChanged.connect(self.update_plot)
        controls.addWidget(QLabel("Mode"))
        controls.addWidget(self.mode_box)

        self.metric_box = QComboBox()
        self.metric_box.addItems(self.METRIC_NAME_TO_LABEL.values())

        self.metric_box.currentTextChanged.connect(self.update_plot)
        controls.addWidget(QLabel("Metric"))
        controls.addWidget(self.metric_box)

        self.capacity_spin = QSpinBox()
        self.capacity_spin.setRange(1, 1_000)
        self.capacity_spin.setKeyboardTracking(False)
        self.capacity_spin.setValue(self.capacity_Gbps)
        self.capacity_spin.valueChanged.connect(
            self._on_capacity_changed
        )
        
        controls.addWidget(QLabel("Link Capacity (Gbps)"))
        controls.addWidget(self.capacity_spin)
        layout.addLayout(controls)

        self.plot = pg.PlotWidget()
        self.plot.addLegend(labelTextSize='10pt')
        self.plot.showGrid(x=True, y=True)
        self.plot.getPlotItem().getAxis('left').setGrid(50)
        self.plot.getPlotItem().getAxis('bottom').setGrid(50)              
        layout.addWidget(self.plot)

        self.file_list = QListWidget()
        self.file_list.setSizePolicy(QSizePolicy.Policy.Preferred, QSizePolicy.Policy.Maximum)
        self.file_list.setSelectionMode(QAbstractItemView.SelectionMode.MultiSelection)
        self.file_list.itemSelectionChanged.connect(self.update_plot)
        layout.addWidget(self.file_list)

        back_btn = QPushButton("Back")
        back_btn.clicked.connect(self.go_back)
        layout.addWidget(back_btn)

        self.setLayout(layout)

    def _adjust_file_list_height(self):
        rows = self.file_list.count()
        if rows == 0:
            return

        row_height = self.file_list.sizeHintForRow(0)
        frame = 2 * self.file_list.frameWidth()
        height = rows * row_height + frame

        self.file_list.setMaximumHeight(min(height, 150))

    def _get_selected_labels(self):
        labels = []

        for i in range(self.file_list.count()):
            item = self.file_list.item(i)
            if item.isSelected():
                widget = self.file_list.itemWidget(item)
                label_widget = widget.layout().itemAt(0).widget()
                labels.append(label_widget.text())

        return labels

    def _create_list_item_widget(self, label):
        container = QWidget()
        layout = QHBoxLayout()
        layout.setContentsMargins(5, 2, 5, 2)

        label_widget = QLabel(label)

        depth_spin = QSpinBox()
        depth_spin.setRange(2, 1000000)
        depth_spin.setKeyboardTracking(False)
        depth_spin.setValue(self.depth_per_label.get(label, 20))
        depth_spin.setFixedWidth(80)

        depth_spin.valueChanged.connect(
            lambda val, lbl=label: self._on_depth_changed(lbl, val)
        )

        layout.addWidget(label_widget)
        layout.addStretch()
        layout.addWidget(QLabel("D:"))
        layout.addWidget(depth_spin)

        container.setLayout(layout)
        return container

    def _on_depth_changed(self, label, value):
        self.depth_per_label[label] = value
        self.update_plot()

    def _on_capacity_changed(self, value):
        self.capacity_Gbps = value
        self.update_plot()

    # ---------------- DATA ---------------- #

    def load_files(self, paths):
        self.data.clear()
        self.file_list.clear()

        root = Path(paths[0])
        window_dir = root / "window"
        schema_path = root / "schema.json"

        if not window_dir.exists() or not schema_path.exists():
            return

        # --- memmap files ---
        arrays = [
            np.memmap(f, dtype=self.WINDOW_DTYPE, mode="r")
            for f in sorted(window_dir.glob("tid=*.bin"))
        ]

        if not arrays:
            return

        # --- load schema ---
        import json
        schema = json.load(open(schema_path))
        indexes = {
            w["duration"]: {
                "id":     w["id"],
                "duration": self._parse_duration(w["duration"]),
                "index":  []
            }
            for w in schema["windows"]
        }

        for arr in arrays:
            wids = arr["window_id"]

            for i in indexes.values():
                wid = i["id"]
                idx = np.nonzero(wids == wid)[0]
                if len(idx):
                    i["index"].append(idx)
                else:
                    i["index"].append(None)

        self.data = {
            "arrays": arrays,
            "indexes": indexes
        }

        for label, index in self.data["indexes"].items():
            item = QListWidgetItem()
            self.file_list.addItem(item)

            widget = self._create_list_item_widget(label)
            item.setSizeHint(widget.sizeHint())
            
            self.file_list.setItemWidget(item, widget)

            self.depth_per_label[label] = 20

        self._adjust_file_list_height()
        
        self.plot.clear()
        self.plot.enableAutoRange()

        if self.file_list.count():
            self.file_list.setCurrentRow(-1)

    # ---------------- CORE ---------------- #

    def update_plot(self):
        self.current_metric = self.METRIC_LABEL_TO_NAME[self.metric_box.currentText()]
        metric_components = self.current_metric.split(' ')
        base_metric = metric_components[0]
        derived_metric = metric_components[1] if len(metric_components) == 2 else None
        
        mode = self.mode_box.currentText()

        if mode == "Time Series":
            if derived_metric is not None:
                self.metric_box.setCurrentText(
                    self.METRIC_NAME_TO_LABEL[base_metric]
                )
                return
            self.plot_time_series(base_metric)

        else:
            self.plot_rolling(base_metric, derived_metric)

    # ---------------- TIME SERIES ---------------- #

    def plot_time_series(self, base_metric):
        self.plot.clear()

        selected = self._get_selected_labels()
        if not selected:
            return

        for i, label in enumerate(selected):

            idx = self.data["indexes"][label]["index"]
            w = self.data["indexes"][label]["duration"]
            ts0 = None
            n_arrays = len(self.data["arrays"])
            
            for j, arr in enumerate(self.data["arrays"]):
                if idx[j] is None:
                    print(f"File {j} has no data")
                    continue

                sub = arr[idx[j]]
                ts = sub["ts"]

                if ts0 is None:
                    ts0 = ts[0]

                t = (ts - ts0) * 1e-9
                y = self._compute_metric(sub, base_metric, w)

                if y is None or len(y) == 0:
                    continue

                is_last = j == n_arrays - 1
                self.plot.plot(t, y, pen=self._pen(label), name=label if is_last else None)

        self.plot.setLabel("bottom", "Time (s)")
        self.plot.setLabel("left", self.METRIC_NAME_TO_LABEL[self.current_metric])

    # ---------------- SLIDING WINDOW ---------------- #
    
    def plot_rolling(self, base_metric, derived_metric):
        if derived_metric == "PMR":
            self._plot_rolling_pmr(base_metric)
        else:
            self._plot_rolling(base_metric, derived_metric)

    def _plot_rolling(self, base_metric, derived_metric):
        self.plot.clear()

        selected = self._get_selected_labels()
        if not selected:
            return

        for i, label in enumerate(selected):

            idx = self.data["indexes"][label]["index"]
            w = self.data["indexes"][label]["duration"]
            d = self.depth_per_label.get(label, 20)
            
            ys = []
            
            for j, arr in enumerate(self.data["arrays"]):
                if idx[j] is None:
                    continue

                sub = arr[idx[j]]
                y = self._compute_metric(sub, base_metric, w)
                ys.append(y)

            y = np.concatenate(ys)

            if derived_metric == "peak":
                y = pd.Series(y).rolling(d).max().to_numpy()
            else:
                y = np.cumsum(y, dtype=float)
                y[d:] = y[d:] - y[:-d]
                y = y[d - 1:] / d

            x = np.arange(len(y)) * w
            
            self.plot.plot(x, y, pen=self._pen(label), name=f"{label} {d}")

        self.plot.setLabel("bottom", "Time (s)")
        self.plot.setLabel("left", self.METRIC_NAME_TO_LABEL[self.current_metric])

    def _plot_rolling_pmr(self, base_metric):
        self.plot.clear()

        selected = self._get_selected_labels()
        if not selected:
            return

        for i, label in enumerate(selected):

            idx = self.data["indexes"][label]["index"]
            w = self.data["indexes"][label]["duration"]
            d = self.depth_per_label.get(label, 20)
            
            ys = []
            
            for j, arr in enumerate(self.data["arrays"]):
                if idx[j] is None:
                    continue

                sub = arr[idx[j]]
                y = self._compute_metric(sub, base_metric, w)
                ys.append(y)

            y = np.concatenate(ys)
            local, pmr = self._compute_pmr_series(y, d)

            if local is None:
                continue

            x = np.arange(len(local)) * w

            # 1. local burstiness curve
            self.plot.plot(
                x,
                local,
                pen=self._pen(label),
                name=f"{label} local PMR({d})"
            )

            # 2. true PMR horizontal line
            if pmr is not None:
                self.plot.plot(
                    [x[0], x[-1]],
                    [pmr, pmr],
                    pen=pg.mkPen((200, 50, 50), width=2),
                    style=pg.QtCore.Qt.PenStyle.DashLine,
                    name=f"{label} PMR({d})"
                )

        self.plot.setLabel("bottom", "Time (s)")
        self.plot.setLabel("left", self.METRIC_NAME_TO_LABEL[self.current_metric])

    # ---------------- METRICS ---------------- #

    def _compute_pmr_series(self, series, d):
        series = np.asarray(series, dtype=float)

        if len(series) < d:
            return None, None

        s = pd.Series(series)

        # -----------------------------
        # Local burstiness (time series)
        # -----------------------------
        roll_max = s.rolling(d).max()
        roll_mean = s.rolling(d).mean()

        with np.errstate(divide='ignore', invalid='ignore'):
            local_pmr = (roll_max / roll_mean).to_numpy()

        # -----------------------------
        # True PMR (scalar)
        # -----------------------------
        agg = s.rolling(d).sum().to_numpy()
        agg = agg[~np.isnan(agg)]

        if len(agg) == 0:
            return local_pmr, None

        true_pmr = np.max(agg) / np.mean(agg)

        return local_pmr, true_pmr

    def _compute_metric(self, data, base_metric, w):
        if base_metric == "bps":
            return data["bytes"] * 8 / w

        if base_metric == "pps":
            return data["packets"] / w

        if base_metric == "iat_mean":
            return data["iat_mean"]

        if base_metric == "iat_var":
            return data["iat_var"]

        if base_metric == "load":
            return data["bytes"] * 8 / (w * self._Gbps_to_bps(self.capacity_Gbps))
        
        return np.array([])

    # ---------------- UTILS ---------------- #

    def _parse_duration(self, s):
        if s.endswith("ns"):
            return float(s[:-2]) * 1e-9
        if s.endswith("us"):
            return float(s[:-2]) * 1e-6
        if s.endswith("ms"):
            return float(s[:-2]) * 1e-3
        if s.endswith("s"):
            return float(s[:-1])

        return 1.0

    def _Gbps_to_bps(self, gbps):
        return gbps * 1_000_000_000
    
    def _label_color(self, label):
        if not hasattr(self, "_label_color_map"):
            self._label_color_map = {}

        if label not in self._label_color_map:
            idx = len(self._label_color_map) % len(self.LABEL_COLORS)
            self._label_color_map[label] = self.LABEL_COLORS[idx]

        return self._label_color_map[label]

    def _pen(self, label):
        return pg.mkPen(color=self._label_color(label), width=2)

    # ---------------- NAV ---------------- #

    def go_back(self):
        self.app.go_to_file_select("burst")
