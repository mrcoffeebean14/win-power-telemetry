# Windows Power Telemetry

> Created by **Mrcoffeebean14**

Windows Power Telemetry is a local Windows performance-monitoring project with a native C++ collector, an optional Event Tracing for Windows (ETW) tracer, a memory-leak test process, and a React dashboard for exploring the resulting telemetry.

The project is designed for performance investigation: collect a time series, identify suspicious CPU, disk, or working-set behavior, and inspect the evidence in a browser without sending telemetry to a remote service.

## What is included

| Component | Purpose | Output |
| --- | --- | --- |
| SysmonPerf | Polls Windows Performance Data Helper (PDH) counters | sysmon_log.csv and console records |
| EtwTracer | Consumes NT Kernel Logger events in real time | trace.etl and anomaly lines in etw_log.json |
| LeakSimulator | Allocates and touches roughly 10 MB every two seconds | A repeatable memory-growth workload |
| React dashboard | Loads a CSV file or polls a locally served CSV | Charts, current values, and anomaly history |

## Architecture

~~~text
Windows PDH counters ──> SysmonPerf ──> sysmon_log.csv ──> React dashboard
                                   └──> console output

NT Kernel Logger ──────> EtwTracer ──> trace.etl
                                   └──> etw_log.json / console output

LeakSimulator ─────────> test process for PDH and ETW working-set analysis
~~~

### PDH collector

TelemetryCollector opens native PDH queries for:

- total processor time: \Processor(_Total)\% Processor Time
- available memory: \Memory\Available MBytes
- physical-disk queue length: \PhysicalDisk(_Total)\Current Disk Queue Length
- optional target-process working set: \Process(<name>)\Working Set

The Logger writes append-only CSV records. AnomalyDetector keeps a ten-sample history by default and reports high CPU, disk-queue spikes, and monotonically increasing target-process working sets.

### ETW tracer

EtwTracer starts the NT Kernel Logger with process, page-fault, and profile flags. EtwConsumer aggregates page-fault counts and an estimated 4 KiB working-set delta per qualifying page-fault event. A target PID can be supplied to focus anomaly detection on one process. ETW tracing requires an elevated Administrator terminal.

The tracer currently runs until interrupted. Its cleanup calls are present for normal shutdown paths, but a future hardening pass should add an explicit Ctrl+C shutdown handler so the ETW session is always stopped when the console process receives a termination signal.

### React dashboard

The dashboard is intentionally local and client-side:

1. Upload a generated sysmon_log.csv, or choose **Connect to Live Backend**.
2. In live mode, Vite serves frontend/public/sysmon_log.csv and the dashboard polls it once per second.
3. papaparse validates and parses the CSV, while recharts renders CPU, memory, disk, and target-process working-set charts.

No API server is required. The native executable must write the CSV into frontend/public when live mode is used.

## Prerequisites

- Windows 10 or newer
- CMake 3.10 or newer
- A C++17 compiler, such as Visual Studio Build Tools with **Desktop development with C++**
- Node.js and npm for the dashboard
- Administrator privileges for EtwTracer

The C++ targets use Windows libraries including PDH, PSAPI, Advapi32, and TDH. They are not portable to Linux or macOS without replacing the Windows-specific implementation.

## Build the native targets

From a Visual Studio developer command prompt:

~~~powershell
cmake -S . -B build
cmake --build build --config Release
~~~

The resulting executables are under the generator-specific build output directory. With a MinGW/MSYS2 environment, select a MinGW generator instead:

~~~bash
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
~~~

### Run the PDH monitor

~~~powershell
.\build\Release\SysmonPerf.exe --interval 1000
~~~

To monitor a specific process working set, pass its PID:

~~~powershell
.\build\Release\SysmonPerf.exe --target-pid <PID> --interval 1000
~~~

For live dashboard mode, write the log directly to the dashboard's public directory. Adjust the executable path for your generator:

~~~powershell
.\build\Release\SysmonPerf.exe --target-pid <PID> | Tee-Object -FilePath .\frontend\public\sysmon_log.csv
~~~

The logger itself writes sysmon_log.csv in its current working directory. If you use shell redirection or Tee-Object, avoid producing two competing CSV files when testing the dashboard.

### Run the ETW tracer

Open an Administrator PowerShell window and run:

~~~powershell
.\build\Release\EtwTracer.exe --target-pid <PID>
~~~

Without --target-pid, the tracer prints significant working-set deltas for all observed process IDs. The ETL file is written as trace.etl in the current working directory and can be opened with Windows Performance Analyzer.

### Run the leak simulator

~~~powershell
.\build\Release\LeakSimulator.exe
~~~

Copy the PID printed by the simulator into a second terminal and pass it to SysmonPerf or EtwTracer. Stop the simulator manually when the experiment is complete; it intentionally retains allocated blocks for the lifetime of the process.

## Run the dashboard

~~~powershell
cd frontend
npm install
npm run dev
~~~

Open the local Vite URL, normally http://localhost:5173. Choose a CSV upload for offline inspection, or start the native collector with a CSV at frontend/public/sysmon_log.csv before selecting live mode.

Useful frontend commands:

~~~powershell
npm run build
npm run lint
npm run preview
~~~

## CSV format

SysmonPerf writes the following header:

~~~csv
Timestamp,CPU_Usage_%,Available_Memory_MB,Disk_Queue_Length,Process_WS_MB,Anomaly,Anomaly_Details
~~~

Anomaly is 1 for a record with one or more detected conditions and 0 otherwise. Process_WS_MB remains 0 when no target PID is being monitored. The frontend ignores rows without Timestamp or CPU_Usage_%.

## Detection behavior

The default detector window is ten samples with a threshold multiplier of 2.0.

- CPU anomalies require a value above the detector's statistical threshold and at least 80% CPU.
- Disk anomalies use the same rolling statistical test with a minimum queue threshold of 2.0.
- Memory anomalies are reported when the collected working set increases on every sample in the full window.
- ETW feeds the detector with a page-fault-derived working-set delta rather than the PDH working-set value.

These are lightweight heuristics for local diagnostics, not a benchmark-grade statistical model. Validate findings against the raw logs and Windows Performance Analyzer before making operational decisions.

## Repository layout

~~~text
.
├── CMakeLists.txt
├── README.md
├── results_summary.md
├── src/
│   ├── main.cpp                 # PDH monitor entry point
│   ├── TelemetryCollector.*     # Windows PDH queries
│   ├── AnomalyDetector.*        # Rolling anomaly heuristics
│   ├── Logger.*                 # CSV and console output
│   ├── EtwTracerMain.cpp        # ETW executable entry point
│   ├── SecurityHelper.*         # Administrator check
│   ├── ETW/                     # ETW controller and consumer
│   └── LeakSimulator/           # Intentional memory-growth workload
└── frontend/
    ├── package.json
    ├── vite.config.js
    ├── public/
    └── src/
        ├── App.jsx
        └── components/          # Upload, dashboard, and chart views
~~~

## Verification status

The source is Windows-specific. Build the C++ targets on Windows with a configured CMake generator. The dashboard can be checked independently with npm run build and npm run lint after installing dependencies.

The checked-in results_summary.md records the project's ETW-versus-PDH test notes. It is a report, not an automatically reproduced benchmark; reproduce measurements on the target hardware before treating them as general performance guarantees.

## Attribution

This project is created by **Mrcoffeebean14**. Text source files carry an attribution marker, and the same authorship is recorded here so the project identity remains visible in source, documentation, and package metadata.

