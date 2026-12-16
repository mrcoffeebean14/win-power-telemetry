// Created by Mrcoffeebean14.
import React from 'react';
import { Cpu, MemoryStick, HardDrive, AlertTriangle } from 'lucide-react';
import MetricChart from './MetricChart';

const Dashboard = ({ data }) => {
  if (!data || data.length === 0) return null;

  const latest = data[data.length - 1];
  const anomalies = data.filter(d => d.Anomaly === 1 || String(d.Anomaly) === 'true');

  return (
    <div className="dashboard">
      
      {/* High-level Stats */}
      <div className="stats-grid">
        <div className="glass-panel stat-card">
          <div className="stat-icon cpu"><Cpu size={24} /></div>
          <div className="stat-info">
            <h3>Current CPU</h3>
            <div className="value">{latest['CPU_Usage_%']} %</div>
          </div>
        </div>
        
        <div className="glass-panel stat-card">
          <div className="stat-icon mem"><MemoryStick size={24} /></div>
          <div className="stat-info">
            <h3>Available Memory</h3>
            <div className="value">{latest['Available_Memory_MB']} MB</div>
          </div>
        </div>
        
        <div className="glass-panel stat-card">
          <div className="stat-icon disk"><HardDrive size={24} /></div>
          <div className="stat-info">
            <h3>Disk Queue</h3>
            <div className="value">{latest['Disk_Queue_Length']}</div>
          </div>
        </div>
        
        <div className="glass-panel stat-card">
          <div className="stat-icon anomaly"><AlertTriangle size={24} /></div>
          <div className="stat-info">
            <h3>Anomalies Detected</h3>
            <div className="value" style={{color: anomalies.length > 0 ? '#ef4444' : '#10b981'}}>
              {anomalies.length}
            </div>
          </div>
        </div>
      </div>

      {/* Charts */}
      <div className="charts-grid">
        <MetricChart 
          data={data} 
          dataKey="CPU_Usage_%" 
          name="CPU Usage" 
          color="#3b82f6" 
          unit="%" 
        />
        <MetricChart 
          data={data} 
          dataKey="Available_Memory_MB" 
          name="Available Memory" 
          color="#8b5cf6" 
          unit="MB" 
        />
        <MetricChart 
          data={data} 
          dataKey="Disk_Queue_Length" 
          name="Disk Queue Length" 
          color="#10b981" 
          unit="" 
        />
        <MetricChart 
          data={data} 
          dataKey="Process_WS_MB" 
          name="Target Process Working Set" 
          color="#f59e0b" 
          unit="MB" 
        />
      </div>

      {/* Anomaly Log */}
      {anomalies.length > 0 && (
        <div className="glass-panel anomaly-log">
          <h3><AlertTriangle size={20} /> Anomaly Events</h3>
          <div className="anomaly-list">
            {anomalies.slice().reverse().map((anomaly, idx) => (
              <div key={idx} className="anomaly-item">
                <div className="timestamp">{anomaly.Timestamp}</div>
                <div className="details">{anomaly.Anomaly_Details}</div>
              </div>
            ))}
          </div>
        </div>
      )}
    </div>
  );
};

export default Dashboard;
