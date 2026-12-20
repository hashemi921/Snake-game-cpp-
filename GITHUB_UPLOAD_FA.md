# راهنمای انتشار در GitHub

## ۱. ساخت مخزن

1. وارد GitHub شو و یک مخزن جدید بساز؛ نام پیشنهادی: `snake-game-cpp`.
2. چون فایل‌های README و `.gitignore` در پروژه آماده‌اند، هنگام ساخت مخزن گزینهٔ اضافه‌کردن README یا `.gitignore` را فعال نکن.
3. تا قبل از تأیید مالکیت و مجوز تصاویر و صداها، مخزن را **Private** نگه دار. جزئیات در `ASSET_RIGHTS.md` و `PUBLICATION_CHECKLIST.md` آمده است.

## ۲. ارسال پروژه با Git

در ترمینال، وارد پوشهٔ استخراج‌شدهٔ `SnakeGame-Portfolio` شو و دستورات زیر را اجرا کن:

```powershell
git init
git add .
git status --short
git commit -m "Prepare Snake Game portfolio release"
git branch -M main
git remote add origin https://github.com/YOUR_USERNAME/snake-game-cpp.git
git push -u origin main
```

عبارت `YOUR_USERNAME` و نشانی مخزن را با آدرس واقعی حساب خودت جایگزین کن.

## ۳. متن معرفی مخزن

محتوای فایل `GITHUB_ABOUT.txt` را در بخش Description قرار بده و موضوع‌های پیشنهادی آن فایل را به‌عنوان Topics اضافه کن.

## ۴. انتشار در LinkedIn

متن انگلیسی آماده در `LINKEDIN_POST.md` قرار دارد. پس از ساخت مخزن، عبارت `[add your repository URL]` را با لینک واقعی GitHub جایگزین کن. بهتر است پیش از انتشار پست، یک یا دو تصویر واقعی از اجرای بازی هم اضافه کنی؛ تصاویر فعلی پروژه فقط artwork و پیش‌نمایش پوسته‌ها هستند.
