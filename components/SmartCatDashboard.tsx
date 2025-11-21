'use client';

import React from 'react';
import './SmartCatDashboard.css'; // อย่าลืม import ไฟล์ CSS ที่ตั้งชื่อไว้นะครับ
import { ref, onValue } from 'firebase/database';
import { useEffect, useState } from 'react';
import { realtimeDb } from '@/lib/firebase';

// กำหนด Type สำหรับข้อมูลที่จะนำมาแสดงผล (เพื่อให้รองรับ TypeScript)
interface DashboardData {
  isCatPresent: boolean;
  foodLevel: number;
  waterLevel: number;
  homeTemp: number;
  homeHumidity: number;
  ammoniaLevel: number;
  catTemp: number;
  waterTurbidity: number;
}

const SmartCatDashboard: React.FC = () => {
  // จำลองข้อมูล (ในอนาคตคุณสามารถดึงค่านี้มาจาก API หรือ State ได้)
  const mockData: DashboardData = {
    isCatPresent: true,
    foodLevel: 75,
    waterLevel: 85,
    homeTemp: 28.5,
    homeHumidity: 60,
    ammoniaLevel: 25,
    catTemp: 38.8,
    waterTurbidity: 5,
  };

  const [data, setData] = useState<DashboardData>(mockData);

  useEffect(() => {
    const currentRef = ref(realtimeDb, 'SmartCatBox_01/CurrentState');
    const unsub = onValue(currentRef, (snap) => {
      if (snap.exists()) setData(snap.val() as DashboardData);
    });
    return () => unsub();
  }, []);  

  return (
    <div className="dashboard-container">
      <header className="header">
        <h1>🏠 Smart Cat Home Dashboard 🐾</h1>
      </header>

      {/* ส่วนแสดงสถานะหลัก */}
      <section className="main-stats">
        <div className="card cat-presence">
          <i className="icon">🐈</i>
          <h2>สถานะแมว</h2>
          <p 
            id="cat-status" 
            className={`status-indicator ${data.isCatPresent ? 'yes' : 'no'}`}
          >
            {data.isCatPresent ? 'Yes' : 'No'}
          </p>
        </div>

        <div className="card food-water">
          <i className="icon">🍚💧</i>
          <h2>ปริมาณอาหารและน้ำคงเหลือ</h2>
          
          <div className="data-group">
            <p>อาหาร: <span id="food-level">{data.foodLevel}%</span></p>
            <div className="progress-bar-container">
              <div 
                className="progress-bar food" 
                style={{ width: `${data.foodLevel}%` }} 
              />
            </div>
          </div>

          <div className="data-group">
            <p>น้ำ: <span id="water-level">{data.waterLevel}%</span></p>
            <div className="progress-bar-container">
              <div 
                className="progress-bar water" 
                style={{ width: `${data.waterLevel}%` }} 
              />
            </div>
          </div>
        </div>
      </section>

      {/* ส่วนแสดงสภาพแวดล้อม */}
      <section className="environmental-stats">
        <div className="card environment-data large-card">
          <h2>🌡️ สภาพแวดล้อมภายในบ้านพัก</h2>
          <div className="data-row">
            <div className="data-item">
              <p className="label">อุณหภูมิบ้าน</p>
              <p className="value primary" id="home-temp">{data.homeTemp}°C</p>
            </div>
            <div className="data-item">
              <p className="label">ความชื้นบ้าน</p>
              <p className="value primary" id="home-humidity">{data.homeHumidity}%</p>
            </div>
            <div className="data-item">
              <p className="label">แอมโมเนีย (NH₃)</p>
              <p className="value caution" id="ammonia-level">{data.ammoniaLevel} ppm</p>
            </div>
          </div>
        </div>
      </section>

      {/* ส่วนแสดงข้อมูลสุขภาพ */}
      <section className="cat-health-stats">
        <div className="card health-data">
          <h2>❤️ ข้อมูลสุขภาพและน้ำ</h2>
          <div className="data-group">
            <p className="label">อุณหภูมิร่างกายแมว</p>
            <p className="value secondary" id="cat-temp">{data.catTemp}°C</p>
          </div>
          <div className="data-group">
            <p className="label">ความขุ่นของน้ำ (ชามน้ำ)</p>
            <p className="value tertiary" id="water-turbidity">{data.waterTurbidity} NTU</p>
          </div>
        </div>
      </section>

      <footer className="footer">
        <p>© 2025 Smart Cat Monitoring System</p>
      </footer>
    </div>
  );
};

export default SmartCatDashboard;