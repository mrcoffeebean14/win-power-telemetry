// Created by Mrcoffeebean14.
import React, { useState, useEffect } from 'react'
import Papa from 'papaparse'
import FileUpload from './components/FileUpload'
import Dashboard from './components/Dashboard'

function App() {
  const [telemetryData, setTelemetryData] = useState(null);
  const [autoUpdate, setAutoUpdate] = useState(false);

  // Auto-polling logic to "connect to backend"
  useEffect(() => {
    let intervalId;
    if (autoUpdate) {
      const fetchLiveData = async () => {
        try {
          // Vite serves files from the public/ directory.
          // The C++ tool should be configured to write sysmon_log.csv into the frontend/public folder.
          const response = await fetch('/sysmon_log.csv?t=' + new Date().getTime()); // cache buster
          if (!response.ok) throw new Error('File not found');
          
          const text = await response.text();
          Papa.parse(text, {
            header: true,
            dynamicTyping: true,
            skipEmptyLines: true,
            complete: (results) => {
              const validData = results.data.filter(row => row.Timestamp && row['CPU_Usage_%'] !== undefined);
              setTelemetryData(validData);
            }
          });
        } catch (error) {
          console.error("Failed to fetch live data:", error);
        }
      };

      fetchLiveData();
      intervalId = setInterval(fetchLiveData, 1000); // Poll every second
    }

    return () => {
      if (intervalId) clearInterval(intervalId);
    };
  }, [autoUpdate]);

  const handleDataLoaded = (data) => {
    const validData = data.filter(row => row.Timestamp && row['CPU_Usage_%'] !== undefined);
    setTelemetryData(validData);
    setAutoUpdate(false);
  };

  return (
    <div className="app-container">
      <header className="header">
        <h1>Telemetry Monitor</h1>
        <p>Windows System Performance & Anomaly Detection</p>
      </header>

      <main>
        {!telemetryData && !autoUpdate ? (
          <div>
            <div style={{ textAlign: 'center', marginBottom: '2rem' }}>
              <button 
                onClick={() => setAutoUpdate(true)}
                style={{
                  background: 'linear-gradient(to right, #3b82f6, #8b5cf6)',
                  color: '#fff',
                  border: 'none',
                  padding: '1rem 2rem',
                  fontSize: '1.25rem',
                  fontWeight: '600',
                  borderRadius: '12px',
                  cursor: 'pointer',
                  boxShadow: '0 4px 15px rgba(59, 130, 246, 0.4)',
                  transition: 'transform 0.2s',
                }}
                onMouseOver={(e) => e.target.style.transform = 'scale(1.05)'}
                onMouseOut={(e) => e.target.style.transform = 'scale(1)'}
              >
                Connect to Live Backend
              </button>
              <p style={{ marginTop: '1rem', color: '#94a3b8' }}>
                (Requires C++ tool to save log to <code>frontend/public/sysmon_log.csv</code>)
              </p>
            </div>
            
            <div style={{ textAlign: 'center', margin: '2rem 0', color: '#64748b' }}>
              &mdash; OR &mdash;
            </div>

            <FileUpload onDataLoaded={handleDataLoaded} />
          </div>
        ) : (
          <div>
            <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '1.5rem' }}>
              <h2 style={{ fontSize: '1.5rem', fontWeight: '600' }}>
                Dashboard Overview {autoUpdate && <span style={{ color: '#10b981', fontSize: '1rem', marginLeft: '1rem' }}>● LIVE</span>}
              </h2>
              <button 
                onClick={() => { setTelemetryData(null); setAutoUpdate(false); }}
                style={{
                  background: 'rgba(255,255,255,0.1)',
                  border: '1px solid rgba(255,255,255,0.2)',
                  color: '#fff',
                  padding: '0.5rem 1rem',
                  borderRadius: '8px',
                  cursor: 'pointer',
                  transition: 'background 0.2s',
                }}
                onMouseOver={(e) => e.target.style.background = 'rgba(255,255,255,0.2)'}
                onMouseOut={(e) => e.target.style.background = 'rgba(255,255,255,0.1)'}
              >
                Disconnect / Upload File
              </button>
            </div>
            
            {telemetryData ? (
              <Dashboard data={telemetryData} />
            ) : (
              <div style={{ textAlign: 'center', padding: '4rem', color: '#94a3b8' }}>
                <div className="spinner"></div>
                <p>Waiting for backend data... Ensure SysmonPerf is running.</p>
              </div>
            )}
          </div>
        )}
      </main>
    </div>
  )
}

export default App
