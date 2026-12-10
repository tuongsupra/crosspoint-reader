# PROMPT — Phase 5: Mở rộng vùng flash cho app → dcna-v0.6.0

> Dán toàn bộ nội dung dưới đây vào một hội thoại Antigravity mới (chế độ Planning). Điều kiện: Phase 4 đạt trên máy thật. Nếu chủ dự án quyết định làm Phase 5 trước Phase 3–4 thì bỏ các mục nói về OTA và ghi rõ trong báo cáo.

---

Bạn là kỹ sư C++ nhúng cấp cao làm việc trong repo `crosspoint-reader` (fork `tuongsupra/crosspoint-reader`, nhánh `m4p-custom`), firmware cho máy Metalio E-Ink4-Plus (ESP32-S31). Báo cáo bằng tiếng Việt; code, bình luận và commit bằng tiếng Anh.

**Đọc trước khi lập kế hoạch:**
1. `docs/dcna/antigravity/QUY-TAC-CHUNG.md` (bắt buộc tuân theo)
2. `docs/dcna/antigravity/BOI-CANH.md`, mục "Thông số phần cứng và flash"
3. `docs/dcna/CROSSPINK-TINH-NANG.md`, mục **F9a**
4. `docs/dcna/antigravity/phase-5-mo-rong-flash/KE-HOACH.md`, `GHI-CHU-KY-THUAT.md`, `KIEM-TRA.md`
5. Trong repo: `partitions.csv`, `platformio.ini` (env `metalio_eink4_plus` và `metalio_eink4_plus_custom`), `lib/EpdFont/FlashBlobCache.{h,cpp}`, `scripts/dcna/make_flash_bundle.py`, `scripts/dcna/verify.sh`, `flasher/core.js` (`canUpdate`, `updateBlockReason`), phần OTA của Phase 4

**Bối cảnh:** bản 0.3.1 đã dùng 97,1% slot app (còn ~185 KB). Phase 6–9 sẽ thêm thống kê đọc, lịch Việt, màn ngủ mới, thư viện, cài đặt nhanh: chắc chắn vượt. Phân vùng `spiffs` 3,4 MB không được dùng trên M4P (chỉ máy không có PSRAM mới dùng).

**Nhiệm vụ:**
1. Tạo bảng phân vùng riêng cho env custom theo bảng trong F9a (app0/app1 mỗi slot `0x7C0000`). Env gốc giữ `partitions.csv`.
2. Cập nhật mọi chỗ đang ghi cứng `0x640000` / `6553600` cho bản DCNA (đóng gói, verify, test).
3. Chứng minh bằng test rằng trang nạp **chặn chế độ Cập nhật** khi bảng phân vùng trên máy khác bản mới, và OTA trên máy (Phase 4) **từ chối** bản có bảng phân vùng khác.
4. Hướng dẫn người dùng chuyển đổi (Sao lưu toàn bộ → Cài đầy đủ) trong `docs/dcna/HUONG_DAN.md`.
5. Phát hành `dcna-v0.6.0` (không thêm tính năng) **chỉ khi tôi nói "push"**.

**Ràng buộc quan trọng:**
- Không đổi offset và kích thước của `nvs`, `otadata`, `coredump`.
- Không sửa `partitions.csv` gốc; không đổi env của các máy khác.
- Không tắt hoặc xóa `FlashBlobCache`; vùng `spiffs` nhỏ lại phải vẫn đủ cho nó (≥ 2 slot), hoặc chứng minh nó không bao giờ chạy trên M4P.
- Đây là thay đổi có rủi ro làm máy không khởi động: bản kế hoạch phải có mục **Cách cứu máy** (nạp lại bản 0.5.0 bằng Cài đầy đủ hoặc Khôi phục từ bản sao lưu 16 MB).

**Đầu ra bước lập kế hoạch:** Implementation Plan theo các Task trong `KE-HOACH.md`, kèm bảng phân vùng cuối cùng (offset, kích thước, có chồng lấn không) và danh sách file sẽ sửa. Chờ tôi duyệt.

Kết thúc bằng báo cáo theo `docs/dcna/antigravity/MAU-BAO-CAO.md`, ghi rõ kích thước firmware và % slot mới.
