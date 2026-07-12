1. Compile and running the C++ binary using CMake
   1.1 Compilation from the `code` directory:
       >> cd proc
       >> mkdir build
       >> cd build
       >> cmake ..
       >> cmake --build .
   1.2 Running from the `code` directory:
       >> ./proc/build/traffic_analyzer <path to PCAP file> <path to config. file> <path to output dir.>

2. Config file:
   See the example config.ini

3. Output directory structure:
   Inside the output directory (called output_dir here) a `schema.json` file and 2 subdirectories:

   	  output_dir/
	      schema.json
              flow/
	          tid=0.bin
		  tid=1.bin
		  ...
		  tid=N_THREADS-1.bin
              window/
	          tid=0.bin
		  tid=1.bin
		  ...
		  tid=N_THREADS-1.bin

4. Python app:
   4.1 Setup:
       Before using the app it is recommended to instantiate a virtual environment and install dependencies.
       From the `code` directory:

   	  >> python3 -m venv venv
	  >> source venv/bin/activate
	  >> pip3 install -r gui/requirements.txt

    4.2 Run:
        Once a schema.json file and binaries are available, run the app from the `code` directory with:

   	  >> python3 gui/main.py

	Select the analysis type and click `Continue`. Then select a directory for the data files:
	- Flow analysis: select the `flow` subdirectory in the output directory you provided
	  to the C++ processing.
	- Time series analysis: select the output directory itself, i.e. the directory containing
	  `flow` and `window` subdirectories and a `schema.json` file.
	  
