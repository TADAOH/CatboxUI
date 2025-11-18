import type { NextConfig } from "next";

const nextConfig = {
  output: 'export', // เพิ่มบรรทัดนี้
  images: { unoptimized: true } // ถ้ามีการใช้ Image component
}
module.exports = nextConfig
