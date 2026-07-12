# flow_data_model.py
import numpy as np
import powerlaw
from scipy.stats import lognorm
from pathlib import Path


class FlowDataModel:
    def __init__(self):
        self.files = {}   # metric -> list of memmaps
        self.flow_dtype = np.dtype([
            ("bytes", np.uint64),
            ("packets", np.uint64),
            ("duration", np.float64),
            ("iat_mean", np.float64),
            ("iat_var", np.float64),
        ])
        self.bins = {}
        self.hist_cache = {}   # metric -> hist
        self.sample_cache = {} # metric -> sample
        self.fit_cache = {}    # (metric, fit type) -> fit params

    def get_bins(self, metric):
        return self.bins[metric]
            
    def get_hist(self, metric):
        return self.hist_cache[metric]

    def get_fit(self, metric, fit_type):
        return self.fit_cache[metric][fit_type]

    def load_directory(self, root: Path, signals=None):
        self.files.clear()
        self.hist_cache.clear()
        self.sample_cache.clear()
        self.fit_cache.clear()

        paths = sorted(root.glob("tid=*.bin"))

        if signals:
            signals.message.emit(f"memmap'ing {len(paths)} files..")
        self.files = [
            np.memmap(p, dtype=self.flow_dtype, mode="r")
            for p in paths
        ]

        if signals:
            signals.message.emit("Calculating histogram bin edges...")
        self._set_bins()

    def _set_bins(self, num_bins=10_000):
        if not self.files:
            return None

        names = self.files[0].dtype.names
        
        limits = {}
        bins = {}
        
        for name in names:
            limits[name] = {"min": float('inf'), "max": float('-inf')}

        for mm in self.files:
            for name in mm.dtype.names:
              limits[name]["min"] = min(limits[name]["min"], np.min(mm[name]))
              limits[name]["max"] = max(limits[name]["max"], np.max(mm[name]))

        for name in names:
            d_min, d_max = limits[name]["min"], limits[name]["max"]
            start_val = d_min if d_min > 0 else 1e-6
            start_exp = np.log10(start_val)
            end_exp = np.log10(d_max)
            bins[name] = np.logspace(start_exp - 1, end_exp + 1, num_bins + 1)

        self.bins = bins
        
    def compute_histogram(self, metric, signals=None):
        if metric in self.hist_cache:
            return

        bins = self.bins[metric]
        hist_total = np.zeros(len(bins) - 1, dtype=np.float64)
        total_files = len(self.files)

        for fi, arr in enumerate(self.files):
            if signals:
                signals.message.emit(
                    f"Computing histogram - processing file {fi}/{total_files}..."
                )
            data = arr[metric]
            hist, _ = np.histogram(data, bins=bins)
            hist_total += hist

        self.hist_cache[metric] = hist_total


    def fit(self, metric, fit_type, n_samples=5, signals=None):
        if metric in self.fit_cache and fit_type in self.fit_cache[metric]:
            return

        if metric not in self.fit_cache:
            self.fit_cache[metric] = {}

        if metric not in self.sample_cache:
            samples = []
            for _ in range(n_samples):
                samples.append(self._sample(metric, signals=signals))
            self.sample_cache[metric] = samples

        ss = self.sample_cache[metric]
            
        if fit_type == "Pareto":
            fit_fn = self._fit_pareto
        elif fit_type == "Log-Normal":
            fit_fn = self._fit_lognormal
        else:
            raise ValueError(f"Unknown fit type: {fit_type}")

        fits = []

        for s in ss:
            fits.append(fit_fn(s, signals=signals))

        mean_fit = tuple(np.mean(fits, axis=0))
        self.fit_cache[metric][fit_type] = mean_fit

    def _sample(self, metric, max_samples=100_000, signals=None):
        if not self.files:
            self.sample_cache[metric] = np.array([])

        n_files = len(self.files)
        
        all_samples = []
        samples_per_file = max_samples // len(self.files)
        

        for fi, mm in enumerate(self.files):
            if signals:
                signals.message.emit(f"Sampling file {fi + 1}/{n_files}...")

            num_records = mm.shape[0]
            if num_records == 0:
                continue

            # Determine how many to pull from this specific file
            n_draw = min(samples_per_file, num_records)

            # Fast random indexing
            indices = np.random.choice(num_records, n_draw, replace=False)

            # Access the specific field via the structured dtype
            all_samples.append(mm[metric][indices])

        return np.concatenate(all_samples)

    def _fit_pareto(self, data, signals=None):
        if signals:
            signals.message.emit("Fitting Pareto...")

        fit = powerlaw.Fit(data)
        return fit.xmin, fit.alpha

    def _fit_lognormal(self, data, signals=None):
        if signals:
            signals.message.emit("Fitting Log-Normal...")

        shape, log, scale = lognorm.fit(data, floc=0)

        mu = np.log(scale)
        sigma = shape

        return mu, sigma
