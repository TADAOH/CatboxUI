This is a [Next.js](https://nextjs.org) project bootstrapped with [`create-next-app`](https://nextjs.org/docs/app/api-reference/cli/create-next-app).

## Getting Started

First, run the development server:

```bash
npm run dev
# or
yarn dev
# or
pnpm dev
# or
bun dev
```

Open [http://localhost:3000](http://localhost:3000) with your browser to see the result.

You can start editing the page by modifying `app/page.tsx`. The page auto-updates as you edit the file.

This project uses [`next/font`](https://nextjs.org/docs/app/building-your-application/optimizing/fonts) to automatically optimize and load [Geist](https://vercel.com/font), a new font family for Vercel.

## Learn More

To learn more about Next.js, take a look at the following resources:

- [Next.js Documentation](https://nextjs.org/docs) - learn about Next.js features and API.
- [Learn Next.js](https://nextjs.org/learn) - an interactive Next.js tutorial.

You can check out [the Next.js GitHub repository](https://github.com/vercel/next.js) - your feedback and contributions are welcome!

## Deploy on Vercel

The easiest way to deploy your Next.js app is to use the [Vercel Platform](https://vercel.com/new?utm_medium=default-template&filter=next.js&utm_source=create-next-app&utm_campaign=create-next-app-readme) from the creators of Next.js.

Check out our [Next.js deployment documentation](https://nextjs.org/docs/app/building-your-application/deploying) for more details.


# firebase deploy

```bash
npm install -g firebase-tools
firebase login
cd C:\Users\YourName\Desktop\MyWebsite
```

```bash
firebase init
```

คำสั่งนี้จะถามคำถามหลายข้อ:


"Which Firebase features do you want to set up...?" ใช้ปุ่มลูกศรเลื่อนไปที่ Hosting: Configure files for Firebase Hosting and (optionally) set up GitHub Action deploys 

แล้วกด Spacebar เพื่อเลือก จากนั้นกด Enter

"Select a default Firebase project for this directory:" 

เลือกโปรเจกต์ที่คุณสร้างไว้ใน Firebase Console จากรายการ

"What do you want to use as your public directory?" (สำคัญ) 

พิมพ์ชื่อโฟลเดอร์ที่เป็น Root ของเว็บไซต์คุณ

ถ้าไฟล์ index.html ของคุณวางอยู่ด้านนอกสุดของโฟลเดอร์ ให้พิมพ์ public (ค่าเริ่มต้น)

ถ้าคุณใช้ Framework (เช่น Next.js, React) โฟลเดอร์นี้อาจจะเป็น out หรือ build
กด Enter

"Configure as a single-page app (rewrite all urls to /index.html)?" 

ถ้าเว็บคุณเป็นแบบ SPA (Single Page Application) พิมพ์ Yes ถ้าเป็นเว็บ HTML ทั่วไป พิมพ์ No กด Enter

"Set up automatic builds and deploys with GitHub?" พิมพ์ No กด Enter

กระบวนการนี้จะสร้างไฟล์ชื่อ firebase.json และ .firebaserc` ในโฟลเดอร์ของคุณ ซึ่งเป็นไฟล์ตั้งค่าสำหรับ Firebase


deploy
```bash
firebase deploy
```

web :  https://catbox-71986.web.app


