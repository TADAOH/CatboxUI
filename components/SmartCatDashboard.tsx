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
    <div className="dashboard-container">
      <header className="header">
        <h1>🏠 Smart Cat Dashboard</h1>
        <p className="last-update">อัปเดต: {data.update_time}</p>
      </header>

      {/* Grid Layout 2 คอลัมน์ */}
      <div className="dashboard-grid">
        
        {/* [Row 1 Left] สถานะแมว */}
        <div className="card status-card">
          <i className="icon">🐈</i>
          <h2>สถานะ</h2>
          <p className={`status-indicator ${data.cat_detected ? 'yes' : 'no'}`}>
            {data.cat_detected ? 'น้องอยู่ข้างใน' : 'ว่าง'}
          </p>
        </div>

        {/* [Row 1 Right] อุณหภูมิ */}
        <div className="card temp-card">
          <i className="icon">🌡️</i>
          <h2>อุณหภูมิ</h2>
          <div className="value-display">
            <span className="value primary">{data.temp_dht22.toFixed(1)}</span>
            <span className="unit">°C</span>
          </div>
          <p className="sub-text">พื้น: {data.temp_ds18b20.toFixed(1)}°C</p>
        </div>

        {/* [Row 2 Left] ความชื้น (รวม Ammonia ไว้ด้วยเพราะเกี่ยวกับอากาศ) */}
        <div className="card humid-card">
          <i className="icon">💧</i>
          <h2>ความชื้น & อากาศ</h2>
          <div className="value-display">
            <span className="value primary">{data.humid_dht22.toFixed(1)}</span>
            <span className="unit">%</span>
          </div>
          <p className="sub-text caution">NH3: {data.ammonia_ppm.toFixed(2)} ppm</p>
        </div>

        {/* [Row 2 Right] น้ำหนัก */}
        <div className="card weight-card">
          <i className="icon">⚖️</i>
          <h2>น้ำหนัก</h2>
          <div className="value-display">
            <span className="weight-val">{data.weight.toFixed(2)}</span>
            <span className="unit">kg</span>
          </div>
        </div>

        {/* [Row 3 Left] คำสั่ง 1: ให้อาหาร */}
        <div className="card control-card feed-card">
          <h3>🥣 สั่งให้อาหาร</h3>
          <button className="btn-feed" onClick={handleFeedNow}>
            Feed Now
          </button>
          <p className="status-text">
            สถานะ: {control.feed_now === 1 ? 'กำลังสั่ง...' : 'รอคำสั่ง'}
          </p>
        </div>

        {/* [Row 3 Right] คำสั่ง 2: ตั้งเวลา */}
        <div className="card control-card schedule-card">
          <h3>⏰ ตั้งเวลา</h3>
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
          <button className="btn-save" onClick={handleSaveSchedule}>
            บันทึก
          </button>
          <p className="saved-time">
            ตั้งไว้: {control.schedule_hour}:{control.schedule_minute.toString().padStart(2, '0')} น.
          </p>
        </div>

      </div>

      <footer className="footer">
        <p>© 2025 Smart Cat Monitoring System</p>
      </footer>
    </div>
  );
};

export default SmartCatDashboard;