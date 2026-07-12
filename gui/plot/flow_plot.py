# flow_plot.py
import pyqtgraph as pg
import numpy as np
from scipy.special import erfc


class FlowPlot(pg.PlotWidget):

    FIT_PENS = {
        "Pareto": pg.mkPen('m', width=2),
        "Log-Normal": pg.mkPen('b', width=2)
    }
    
    def __init__(self):
        super().__init__()
        self.setLogMode(x=True, y=True)
        self.showGrid(x=True, y=True)
        self.addLegend(labelTextSize='10pt')
        self.getPlotItem().getAxis('left').setGrid(50)
        self.getPlotItem().getAxis('bottom').setGrid(50)        
        
        self.clear_caches()
        
    def clear_caches(self):
        self.dist_cache = {}
        self.fit_cache = {}
        self.range_cache = {}
        
    def plot_histogram(self, metric, bins, hist, plot_type):
        self.clear()
        y = self._get_or_set_dist(metric, hist, plot_type)
        self.range_cache[metric] = self._data_range(bins, hist)
        self.plot(bins, y, stepMode=True, pen=pg.mkPen('k', width=2), name="Histogram")

    def overlay_fit(self, metric, bins, fit, fit_type):
        xmin_data, xmax_data = self.range_cache[metric]
        if fit_type == "Log-Normal":
            xmax_data = 1e5
            
        x_fit = np.logspace(np.log10(xmin_data), np.log10(xmax_data), 300)
        y_fit = self._get_or_set_fit(metric, fit_type, x_fit, fit)

        self.plot(x_fit, y_fit, pen=self.FIT_PENS[fit_type], name=f"{fit_type} Fit")
        
    def _get_or_set_dist(self, metric, hist, plot_type):
        if metric not in self.dist_cache:
            self.dist_cache[metric] = {}
            
            cdf = np.cumsum(hist)
            cdf = cdf / cdf[-1]
            ccdf = 1 - cdf

            self.dist_cache[metric]["CDF"]  = cdf
            self.dist_cache[metric]["CCDF"] = 1 - cdf

        return self.dist_cache[metric][plot_type]

    def _get_or_set_fit(self, metric, fit_type, x_fit, fit):
        if metric in self.fit_cache and fit_type in self.fit_cache[metric]:
            return self.fit_cache[metric][fit_type]

        if metric not in self.fit_cache:
            self.fit_cache[metric] = {}
        
        if fit_type == "Pareto":
            xmin, alpha = fit
            mask = x_fit >= xmin
            y = np.zeros_like(x_fit)
            y[mask] = (x_fit[mask] / xmin) ** (-alpha)

        elif fit_type == "Log-Normal":
            mu, sigma = fit
            z = (np.log(x_fit) - mu) / (sigma * np.sqrt(2))
            y = 0.5 * erfc(z)

        else:
            raise ValueError("Unknown fit type")

        
        self.fit_cache[metric][fit_type] = y
        return y
        
    def _data_range(self, bins, hist):
        mask = hist > 0
        if not np.any(mask):
            return None, None

        idx = np.where(mask)[0]

        xmin_data = bins[idx[0]]
        xmax_data = bins[idx[-1] + 1]  # +1 because bins are edges

        return xmin_data, xmax_data        
