'use client';

import React, { useEffect, useState } from 'react';
import './SmartCatDashboard.css';
import { ref, onValue } from 'firebase/database';
import { realtimeDb } from '@/lib/firebase';

// 1. ปรับ Interface ให้ตรงกับ C++ Code (Snake Case ตาม Firebase)
interface DashboardData {
  cat_detected: boolean;
  weight: number;         // แทน foodLevel/waterLevel
  temp_dht22: number;     // แทน homeTemp
  humid_dht22: number;    // แทน homeHumidity
  ammonia_ppm: number;    // แทน ammoniaLevel
  temp_ds18b20: number;   // แทน catTemp
  update_time: string;    // เพิ่มเข้ามา
}

const SmartCatDashboard: React.FC = () => {
  // Mock Data: ใช้โครงสร้างเดียวกับที่ ESP32 ส่งมา
  const mockData: DashboardData = {
    cat_detected: false,
    weight: 0.0,
    temp_dht22: 0,
    humid_dht22: 0,
    ammonia_ppm: 0,
    temp_ds18b20: 0,
    update_time: "--:--:--"
  };

  const [data, setData] = useState<DashboardData>(mockData);

  useEffect(() => {
    // path ตรงกับ: Firebase.RTDB.setFloat(&fbdo, "/SmartCatBox_01/CurrentState/...", ...);
    const currentRef = ref(realtimeDb, 'SmartCatBox_01/CurrentState');
    
    const unsub = onValue(currentRef, (snap) => {
      if (snap.exists()) {
        const val = snap.val();
        // Set data โดยตรงเพราะชื่อ key ตรงกันแล้ว
        setData({
            cat_detected: val.cat_detected || false,
            weight: val.weight || 0,
            temp_dht22: val.temp_dht22 || 0,
            humid_dht22: val.humid_dht22 || 0,
            ammonia_ppm: val.ammonia_ppm || 0,
            temp_ds18b20: val.temp_ds18b20 || 0,
            update_time: val.update_time || "N/A"
        });
      }
    });
    return () => unsub();
  }, []);   

  return (
    <div className="dashboard-container">
      <header className="header">
        <h1>🏠 Smart Cat Home Dashboard 🐾</h1>
        <p className="last-update">อัปเดตล่าสุด: {data.update_time}</p>
      </header>

      {/* ส่วนแสดงสถานะหลัก */}
      <section className="main-stats">
        <div className="card cat-presence">
          <i className="icon">🐈</i>
          <h2>สถานะแมว</h2>
          <p 
            id="cat-status" 
            className={`status-indicator ${data.cat_detected ? 'yes' : 'no'}`}
          >
            {data.cat_detected ? 'น้องอยู่ข้างใน' : 'ว่าง'}
          </p>
        </div>

        {/* เปลี่ยนจาก อาหาร/น้ำ เป็น น้ำหนัก (Weight) ตามข้อมูล C++ */}
        <div className="card weight-card">
          <i className="icon">⚖️</i>
          <h2>น้ำหนักปัจจุบัน</h2>
          <div className="weight-display">
             <span className="weight-value">{data.weight.toFixed(2)}</span>
             <span className="weight-unit"> g</span>
          </div>
          <p className="sub-text">เซ็นเซอร์ Load Cell</p>
        </div>
      </section>

      {/* ส่วนแสดงสภาพแวดล้อม */}
      <section className="environmental-stats">
        <div className="card environment-data large-card">
          <h2>🌡️ สภาพแวดล้อม (DHT22 & MQ)</h2>
          <div className="data-row">
            <div className="data-item">
              <p className="label">อุณหภูมิห้อง</p>
              <p className="value primary">{data.temp_dht22.toFixed(1)}°C</p>
            </div>
            <div className="data-item">
              <p className="label">ความชื้น</p>
              <p className="value primary">{data.humid_dht22.toFixed(1)}%</p>
            </div>
            <div className="data-item">
              <p className="label">แอมโมเนีย</p>
              <p className="value caution">{data.ammonia_ppm.toFixed(2)} ppm</p>
            </div>
          </div>
        </div>
      </section>

      {/* ส่วนแสดงข้อมูลเฉพาะจุด */}
      <section className="cat-health-stats">
        <div className="card health-data">
          <h2>🌡️ อุณหภูมิจุดสัมผัส (DS18B20)</h2>
          <div className="data-group center-content">
            <p className="label">อุณหภูมิพื้น/ตัวแมว</p>
            <p className="value secondary">{data.temp_ds18b20.toFixed(1)}°C</p>
          </div>
          {/* ลบ waterTurbidity ออกเนื่องจากไม่มีใน C++ */}
        </div>
      </section>

      <footer className="footer">
        <p>© 2025 Smart Cat Monitoring System | Connected to SmartCatBox_01</p>
      </footer>
    </div>
  );
};

export default SmartCatDashboard;