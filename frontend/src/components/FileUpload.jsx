// Created by Mrcoffeebean14.
import React, { useCallback, useState } from 'react';
import { UploadCloud } from 'lucide-react';
import Papa from 'papaparse';

const FileUpload = ({ onDataLoaded }) => {
  const [isDragging, setIsDragging] = useState(false);

  const handleDrag = useCallback((e) => {
    e.preventDefault();
    e.stopPropagation();
    if (e.type === 'dragenter' || e.type === 'dragover') {
      setIsDragging(true);
    } else if (e.type === 'dragleave') {
      setIsDragging(false);
    }
  }, []);

  const handleDrop = useCallback((e) => {
    e.preventDefault();
    e.stopPropagation();
    setIsDragging(false);

    if (e.dataTransfer.files && e.dataTransfer.files[0]) {
      handleFile(e.dataTransfer.files[0]);
    }
  }, []);

  const handleChange = (e) => {
    e.preventDefault();
    if (e.target.files && e.target.files[0]) {
      handleFile(e.target.files[0]);
    }
  };

  const handleFile = (file) => {
    Papa.parse(file, {
      header: true,
      dynamicTyping: true,
      skipEmptyLines: true,
      complete: (results) => {
        onDataLoaded(results.data);
      },
      error: (error) => {
        console.error("Error parsing CSV:", error);
        alert("Failed to parse the CSV file.");
      }
    });
  };

  return (
    <div 
      className={`glass-panel upload-container ${isDragging ? 'drag-active' : ''}`}
      onDragEnter={handleDrag}
      onDragLeave={handleDrag}
      onDragOver={handleDrag}
      onDrop={handleDrop}
      onClick={() => document.getElementById('file-upload').click()}
    >
      <input
        id="file-upload"
        type="file"
        accept=".csv"
        style={{ display: 'none' }}
        onChange={handleChange}
      />
      <UploadCloud size={64} className="upload-icon" />
      <h2 className="upload-text">Upload sysmon_log.csv</h2>
      <p className="upload-subtext">Drag and drop your telemetry file here, or click to browse</p>
    </div>
  );
};

export default FileUpload;
