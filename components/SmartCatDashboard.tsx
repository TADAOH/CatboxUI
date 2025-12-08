'use client';

import React, { useEffect, useState } from 'react';
import './SmartCatDashboard.css';
import { ref, onValue, update } from 'firebase/database';
import { realtimeDb } from '@/lib/firebase';

interface DashboardData {
  cat_detected: boolean;
  weight: number;
  temp_dht22: number;
  humid_dht22: number;
  ammonia_ppm: number;
  temp_ds18b20: number;
  update_time: string;
}

interface ControlData {
  feed_now: number;
  schedule_hour: number;
  schedule_minute: number;
}

const SmartCatDashboard: React.FC = () => {
  const [data, setData] = useState<DashboardData>({
    cat_detected: false,
    weight: 0.0,
    temp_dht22: 0,
    humid_dht22: 0,
    ammonia_ppm: 0,
    temp_ds18b20: 0,
    update_time: "--:--:--"
  });

  const [control, setControl] = useState<ControlData>({
    feed_now: 0,
    schedule_hour: 12,
    schedule_minute: 0
  });

  const [inputHour, setInputHour] = useState<number>(12);
  const [inputMinute, setInputMinute] = useState<number>(0);

  useEffect(() => {
    const currentRef = ref(realtimeDb, 'SmartCatBox_01/CurrentState');
    const unsub = onValue(currentRef, (snap) => {
      if (snap.exists()) {
        const val = snap.val();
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

  useEffect(() => {
    const controlRef = ref(realtimeDb, 'SmartCatBox_01/Control');
    const unsub = onValue(controlRef, (snap) => {
      if (snap.exists()) {
        const val = snap.val();
        setControl(val);
        setInputHour(val.schedule_hour || 0);
        setInputMinute(val.schedule_minute || 0);
      }
    });
    return () => unsub();
  }, []);

  const handleFeedNow = () => {
    update(ref(realtimeDb, 'SmartCatBox_01/Control'), { feed_now: 1 })
      .then(() => alert("🥣 ส่งคำสั่งให้อาหารแล้ว!"))
      .catch((error) => alert("Error: " + error.message));
  };

  const handleSaveSchedule = () => {
    if (inputHour < 0 || inputHour > 23 || inputMinute < 0 || inputMinute > 59) {
      alert("กรุณาระบุเวลาให้ถูกต้อง");
      return;
    }
    update(ref(realtimeDb, 'SmartCatBox_01/Control'), {
      schedule_hour: Number(inputHour),
      schedule_minute: Number(inputMinute)
    }).then(() => {
      alert(`⏰ บันทึกเวลา ${inputHour}:${inputMinute.toString().padStart(2, '0')} น. แล้ว`);
    });
  };

  return (
    <div className="dashboard-wrapper">
      <div className="dashboard-container">
        <header className="header">
          <div className="header-content">
            <h1>🏠 Smart Cat Home</h1>
            <span className="badge-update">Update: {data.update_time}</span>
          </div>
        </header>

        <div className="dashboard-grid">
          
          {/* Row 1 Left: Status */}
          <div className={`card status-card ${data.cat_detected ? 'active-glow' : ''}`}>
            {/* ใช้ class 'status' เพื่อดึงสีเขียวมินต์ */}
            <div className="icon-bg status">🐈</div>
            <div className="card-info">
              <h2>สถานะแมว</h2>
              <p className={`status-text-large ${data.cat_detected ? 'text-active' : 'text-inactive'}`}>
                {data.cat_detected ? 'อยู่ในห้องน้ำ' : 'ว่าง'}
              </p>
            </div>
          </div>

          {/* Row 1 Right: Temp */}
          <div className="card">
            {/* ใช้ class 'temp' เพื่อดึงสีชมพู-ม่วง */}
            <div className="icon-bg temp">🌡️</div>
            <div className="card-info">
              <h2>อุณหภูมิห้อง</h2>
              <div className="value-group">
                <span className="big-value">{data.temp_dht22.toFixed(1)}</span>
                <span className="unit">°C</span>
              </div>
              <p className="sub-detail">พื้น: {data.temp_ds18b20.toFixed(1)}°C</p>
            </div>
          </div>

          {/* Row 2 Left: Humidity/Air */}
          <div className="card">
             {/* ใช้ class 'humid' เพื่อดึงสีฟ้า-น้ำเงิน */}
            <div className="icon-bg humid">💧</div>
            <div className="card-info">
              <h2>ความชื้น & อากาศ</h2>
              <div className="value-group">
                <span className="big-value">{data.humid_dht22.toFixed(1)}</span>
                <span className="unit">%</span>
              </div>
              <p className={`sub-detail ${data.ammonia_ppm > 50 ? 'text-danger' : ''}`}>
                NH₃: {data.ammonia_ppm.toFixed(2)} ppm
              </p>
            </div>
          </div>

          {/* Row 2 Right: Weight */}
          <div className="card">
             {/* ใช้ class 'weight' เพื่อดึงสีม่วง-ฟ้า */}
            <div className="icon-bg weight">⚖️</div>
            <div className="card-info">
              <h2>น้ำหนัก</h2>
              <div className="value-group">
                <span className="big-value">{data.weight.toFixed(2)}</span>
                <span className="unit">kg</span>
              </div>
            </div>
          </div>

          {/* Row 3 Left: Feed Control */}
          <div className="card control-card">
             {/* ใช้ class 'feed' เพื่อดึงสีรุ้ง */}
            <div className="icon-bg feed">🥣</div>
            <div className="card-info full-width">
              <h2>สั่งให้อาหาร</h2>
              <button 
                className={`btn-feed ${control.feed_now === 1 ? 'feeding' : ''}`} 
                onClick={handleFeedNow}
                disabled={control.feed_now === 1}
              >
                {control.feed_now === 1 ? 'กำลังเทอาหาร...' : '🍖 Feed Now'}
              </button>
            </div>
          </div>

          {/* Row 3 Right: Schedule Control */}
          <div className="card control-card">
             {/* ใช้ class 'time' เพื่อดึงสีน้ำเงินเข้ม */}
            <div className="icon-bg time">⏰</div>
            <div className="card-info full-width">
              <h2>ตั้งเวลา</h2>
              <div className="time-input-group">
                <input 
                  type="number" min="0" max="23"
                  value={inputHour}
                  onChange={(e) => setInputHour(parseInt(e.target.value) || 0)}
                />
                <span className="colon">:</span>
                <input 
                  type="number" min="0" max="59"
                  value={inputMinute}
                  onChange={(e) => setInputMinute(parseInt(e.target.value) || 0)}
                />
              </div>
              <button className="btn-save" onClick={handleSaveSchedule}>บันทึกเวลา</button>
              <p className="saved-time-text">
                ตั้งไว้: {control.schedule_hour}:{control.schedule_minute.toString().padStart(2, '0')} น.
              </p>
            </div>
          </div>

        </div>
        
        <footer className="footer">
            Smart Cat Monitoring System © 2025
        </footer>
      </div>
    </div>
  );
};

export default SmartCatDashboard;