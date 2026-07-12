# Traffic Analyzer

## 1. Compile and Run the C++ Binary Using CMake

### 1.1 Compilation

From the top-level directory:

```bash
cd proc
mkdir build
cd build
cmake ..
cmake --build .
```

### 1.2 Running

From the top-level directory:

```bash
./proc/build/traffic_analyzer <path to PCAP file> <path to config file> <path to output directory>
```

---

## 2. Configuration File

See the example configuration file:

`config.ini`

---

## 3. Output Directory Structure

Inside the output directory (referred to as `output_dir` below), the following structure is created:

```text
output_dir/
├── schema.json
├── flow/
│   ├── tid=0.bin
│   ├── tid=1.bin
│   └── ...
│   └── tid=N_THREADS-1.bin
└── window/
    ├── tid=0.bin
    ├── tid=1.bin
    └── ...
    └── tid=N_THREADS-1.bin
```

---

## 4. Python Application

### 4.1 Setup

Before using the application, it is recommended to create a virtual environment and install the required dependencies.

From the top-level directory:

```bash
python3 -m venv venv
source venv/bin/activate
pip3 install -r gui/requirements.txt
```

### 4.2 Running the Application

Once a `schema.json` file and binary output files are available, run the application from the top-level directory:

```bash
python3 gui/main.py
```

Select the analysis type and click **Continue**. Then select a directory containing the data files:

- **Flow analysis:**  
  Select the `flow` subdirectory inside the output directory provided to the C++ processor.

- **Time series analysis:**  
  Select the output directory itself, i.e., the directory containing:

  - `schema.json`
  - `flow/`
  - `window/`
