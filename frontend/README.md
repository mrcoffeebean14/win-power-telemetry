# Telemetry dashboard

> Created by **Mrcoffeebean14**

This directory contains the React/Vite dashboard for Windows Power Telemetry. It accepts a generated sysmon_log.csv through drag-and-drop or polls public/sysmon_log.csv once per second in live mode.

From this directory:

~~~powershell
npm install
npm run dev
~~~

Validation commands:

~~~powershell
npm run build
npm run lint
~~~

The native collector is documented in the repository root README.
