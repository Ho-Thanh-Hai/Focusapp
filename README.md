# Focus Pro v3.0 — Lá chắn chống nghiện YouTube hoạt hình AI & TikTok

Kết hợp ứng dụng Windows native C++20/Direct2D 144Hz (**Focus Pro**) và tiện ích mở rộng Manifest V3 (**Focus Shield**) cho **Google Chrome & Cốc Cốc** nhằm cắt đứt thói quen xem TikTok / hoạt hình AI / review phim dài hàng tiếng mà vẫn dùng YouTube học tập, tra cứu tài liệu bình thường.

## Tính năng chính
1. **Khung giờ khóa cố định lưu lâu dài (Tab `📅 Giờ Khóa`)**
   - Tạo và lưu nhiều khung giờ (chọn riêng từng thứ `T2..CN`), hỗ trợ **khóa xuyên đêm** (ví dụ `22:30 → 07:00`).
   - Lưu bền vững vào `schedules.txt` qua mọi lần tắt/mở máy.
   - Trong giờ khóa: tự động khóa cứng TikTok, bật lá chắn YouTube và chặn toàn bộ `blacklist.txt` kể cả khi chưa bấm Pomodoro hoặc đang nghỉ 5 phút Pomodoro.
2. **YouTube "Chỉ Tìm Kiếm" + Cổng Mục Đích**
   - Ẩn 100% đề xuất Trang chủ, ẩn & khóa YouTube Shorts, ẩn cột gợi ý bên phải và màn hình cuối video.
   - Nhập mục đích học tập & chọn thời lượng phiên (`15p / 30p / 60p`); hết phiên tự dừng video.
3. **Bộ lọc kép chống hoạt hình AI**
   - **Cấp 1 (Khóa chết)**: Chặn các mẫu tu tiên, xuyên không, trọng sinh, review/tóm tắt phim, donghua, hoạt hình AI/3D, mèo AI, full bộ, Shorts… (không có nút xin mở).
   - **Cấp 2 (Vùng xám)**: Video danh mục *Phim & Hoạt hình / Giải trí* (hoặc >45 phút ngoài Giáo dục) thiếu từ khóa học tập/kỹ thuật. Nếu là tài liệu học bị nhận diện nhầm, có thể xin mở riêng 1 video sau 30 giây chờ + ghi lý do.
   - Không chặn nhầm video kỹ thuật/học tập (`Blender`, `Unity`, `Unreal`, `C++`, `Python`, `rigging`, `shader`, `tutorial`, `course`, `IELTS`…).
4. **Khóa cứng 2 chiều & Bảo hiểm an toàn Windows 2 tầng**
   - **App ↔ Extension canh chừng chéo**: mở trang quản lý Extension (`chrome://extensions`, `coccoc://extensions`) hoặc mở YouTube thiếu Extension (Ẩn danh / trình duyệt lạ) sẽ bị đóng tab. Nếu tắt ép `Focus app.exe`, Extension vẫn tự duy trì lịch khóa bằng bộ nhớ cache cục bộ.
   - **Tầng 1 — `An Toàn Kỹ Thuật`**: ngắt ngay mọi lệnh gửi phím `SendInput`, hook cửa sổ và Dynamic Island nếu xung đột phần mềm (Extension trình duyệt vẫn khóa TikTok & phim AI).
   - **Tầng 2 — `Tắt Khẩn Cấp Toàn Bộ`**: chờ đếm ngược 3 phút + gõ tay chính xác mã ngẫu nhiên 64 ký tự (chặn `Ctrl+V`).
   - Tự thoát khi vào **Windows Safe Mode**, không cản trở Shutdown/Restart, chống kẹt phím khi trình duyệt treo.

## Cách chạy Focus Pro
- Mở **`Chay Focus App.bat`** hoặc chạy trực tiếp `x64\Release\Focus app.exe`.
- Khi bật **Khởi động ngầm cùng Windows** trong tab `🛡️ Chặn & Cài Đặt`, app sẽ tự chạy dưới System Tray & Dynamic Island với cờ `--startup`.
- Lần đầu khởi chạy, 2 khung giờ mẫu trong `schedules.txt` được để ở trạng thái **TẮT** để bạn tự chọn đúng giờ rồi mới bật.

## Hướng dẫn 3 bước cài Extension cho Chrome & Cốc Cốc
1. Mở `chrome://extensions` (Chrome) hoặc `coccoc://extensions` (Cốc Cốc).
2. Bật **Chế độ dành cho nhà phát triển (Developer mode)** ở góc trên bên phải.
3. Nhấn **Tải tiện ích đã giải nén (Load unpacked)** và chọn thư mục **`FocusExtension/`** của dự án này.
   - *(Tuỳ chọn)* Bấm **Chi tiết (Details)** → bật **Cho phép ở chế độ ẩn danh (Allow in Incognito)** nếu bạn muốn tra cứu YouTube trong cửa sổ ẩn danh.
   - Thực hiện tương tự cho mọi profile Chrome/Cốc Cốc bạn sử dụng (mở tab YouTube ở profile thiếu Extension trong giờ khóa sẽ bị Focus Pro tự đóng).

## Tự kiểm tra (Self-test)
- C++: `& ".\x64\Release\Focus app.exe" --self-test`
- Extension JS: `node FocusExtension/tests/run_tests.js`

## Nhánh Git
- `firststep`: mã nguồn gốc ban đầu trước bản nâng cấp v3.0.
- `main`: mã nguồn Focus Pro v3.0 + `FocusExtension/`.
