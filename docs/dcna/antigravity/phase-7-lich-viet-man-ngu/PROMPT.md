# PROMPT — Phase 7: Lịch Việt và màn hình ngủ mới → dcna-v0.8.0

> Dán toàn bộ nội dung dưới đây vào một hội thoại Antigravity mới (chế độ Planning). Điều kiện: Phase 6 đạt trên máy thật (màn ngủ "Thống kê đọc" cần dữ liệu của Phase 6).

---

Bạn là kỹ sư C++ nhúng cấp cao làm việc trong repo `crosspoint-reader` (fork `tuongsupra/crosspoint-reader`, nhánh `m4p-custom`), firmware cho máy Metalio E-Ink4-Plus (ESP32-S31). Báo cáo bằng tiếng Việt; code, bình luận và commit bằng tiếng Anh.

**Đọc trước khi lập kế hoạch:**
1. `docs/dcna/antigravity/QUY-TAC-CHUNG.md` (bắt buộc tuân theo)
2. `docs/dcna/antigravity/BOI-CANH.md`
3. `docs/dcna/CROSSPINK-TINH-NANG.md`: mục **0**, **F10**, **F11** và "Quyết định đã chốt cho F9–F13"
4. `docs/dcna/antigravity/phase-7-lich-viet-man-ngu/KE-HOACH.md`, `GHI-CHU-KY-THUAT.md`, `KIEM-TRA.md`
5. Trong repo: `src/activities/boot_sleep/SleepActivity.{h,cpp}`; `src/CrossPointSettings.h` (`SLEEP_SCREEN_MODE`); `src/SettingsList.cpp` (`SLEEP_SCREEN_VALUES`); `src/ClippingStore.h`, `src/clippings/`; `lib/LibraryIndex/`; `lib/hal/HalClock.h`; `lib/TrustedTime/TrustedTime.h`; thư viện thống kê của Phase 6

**Nhiệm vụ:**
1. Thư viện thuần `lib/VnCalendar/`: dương ↔ âm lịch Việt Nam (UTC+7, 1900–2100), can chi, tiết khí, trực, sao Hoàng Đạo/Hắc Đạo, giờ hoàng đạo, ngày lễ dương và âm lịch. Có gtest viết **trước**, kiểm bằng bảng mốc trong `GHI-CHU-KY-THUAT.md`.
2. Ứng dụng **Lịch Việt** từ màn chính: lưới tháng có ngày âm, chi tiết một ngày.
3. Sáu kiểu **màn hình ngủ** mới (F11) và **Dòng trạng thái màn ngủ** (tối đa 64 ký tự, 2 dòng).
4. Phát hành `dcna-v0.8.0` **chỉ khi tôi nói "push"**.

**Ràng buộc quan trọng:**
- Không dịch ngược hay chép code CrossPink. **Không chép mã `amlich` của Hồ Ngọc Đức** (giấy phép chỉ cho phi thương mại). Viết lại từ công thức thiên văn công khai (Meeus) và ghi nguồn công thức trong bình luận.
- Kiểu màn ngủ mới **thêm vào cuối** enum `SLEEP_SCREEN_MODE` (giá trị đã lưu của người dùng không được đổi nghĩa). Env gốc không thấy các kiểu mới.
- Thiếu dữ liệu thì vẽ màn ngủ mặc định, không treo, không để màn hình trắng.
- Vào ngủ không được chậm hơn kiểu "Ảnh bìa" quá 1,5 giây (đo trên máy, ghi log).
- Dùng skill `dcna-screen`, `dcna-setting`, `dcna-ui-string`.

**Đầu ra bước lập kế hoạch:** Implementation Plan theo các Task trong `KE-HOACH.md`, liệt kê file sẽ tạo/sửa, test sẽ viết, ước tính tăng kích thước firmware (bảng tiết khí/ngày lễ). Chờ tôi duyệt.

Kết thúc bằng báo cáo theo `docs/dcna/antigravity/MAU-BAO-CAO.md`, kèm ảnh chụp từng kiểu màn ngủ mới (simulator nếu chạy được).
