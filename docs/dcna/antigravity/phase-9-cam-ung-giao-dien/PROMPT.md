# PROMPT — Phase 9: Cảm ứng và giao diện → dcna-v0.10.0

> Dán toàn bộ nội dung dưới đây vào một hội thoại Antigravity mới (chế độ Planning). Điều kiện: Phase 8 đạt trên máy thật.

---

Bạn là kỹ sư C++ nhúng cấp cao làm việc trong repo `crosspoint-reader` (fork `tuongsupra/crosspoint-reader`, nhánh `m4p-custom`), firmware cho máy Metalio E-Ink4-Plus (ESP32-S31). Báo cáo bằng tiếng Việt; code, bình luận và commit bằng tiếng Anh.

**Đọc trước khi lập kế hoạch:**
1. `docs/dcna/antigravity/QUY-TAC-CHUNG.md` (bắt buộc tuân theo)
2. `docs/dcna/antigravity/BOI-CANH.md`
3. `docs/dcna/CROSSPINK-TINH-NANG.md`: mục **0**, **F13** và "Quyết định đã chốt cho F9–F13"
4. `docs/dcna/antigravity/phase-9-cam-ung-giao-dien/KE-HOACH.md`, `GHI-CHU-KY-THUAT.md`, `KIEM-TRA.md`
5. Trong repo: `src/MappedInputManager.h`; `src/activities/reader/ReaderUtils.h` (`detectTouchPageTurn`, `isInMenuTapZone`); `src/CrossPointSettings.h` (`touchReaderControls`, `pageTurnGesture`, `previousPageGesture`); `src/activities/util/FrontlightPanelActivity.cpp`; `src/activities/util/KeyboardEntryActivity.{h,cpp}`; `freeink-sdk/libs/ui/FreeInkUI/include/components/keyboard/keyboard.h`; `freeink-sdk/libs/display/FreeInkDisplay/src/driver/EpdiyDriver.cpp`; `freeink-sdk/libs/hardware/MetalioPlusBoard/include/MetalioPlusEpdBoard.h`; phần kéo mép chỉnh đèn của Phase 4

**Nhiệm vụ:** làm F13 theo đặc tả, theo thứ tự ưu tiên:
1. **Vùng chạm khi đọc**: thêm Hai vùng dọc, Ba vùng dọc, Ba vùng dọc đảo (logic thuần, có test).
2. **Cài đặt nhanh**: bảng mở bằng vuốt xuống từ mép trên và từ menu đọc; Khóa nhanh.
3. **Bộ gõ tiếng Việt Telex** cho bàn phím trên màn hình, nút VI/EN (logic thuần, có test).
4. **Gợn chạm** (mặc định Tắt).
5. **Chỉnh VCOM** và **Thử bóng mờ** (chỉ làm nếu khảo sát xác nhận đặt VCOM lúc chạy được mà không sửa submodule SDK).
6. **Hiệu ứng lật trang** (mặc định Không) — chỉ làm sau khi chủ dự án xác nhận danh sách hiệu ứng (xem ghi chú trong F13).
7. Phát hành `dcna-v0.10.0` **chỉ khi tôi nói "push"**.

**Ràng buộc quan trọng:**
- Không dịch ngược hay chép code CrossPink.
- **Không sửa submodule `freeink-sdk`.** Cần gì từ SDK mà không có API thì dừng lại báo tôi kèm phương án.
- Không làm trùng tính năng kéo mép chỉnh đèn (Phase 4) và các cài đặt chạm/cử chỉ CrossPoint đã có: chỉ thêm lựa chọn.
- Mỗi mục 1–6 là một nhóm commit riêng, tắt được bằng cài đặt; mục nào không đạt trên máy thì có thể bỏ khỏi bản phát hành mà không ảnh hưởng mục khác.
- Logic thuần (vùng chạm, Telex, bố cục ô cài đặt nhanh, kẹp giá trị VCOM) có gtest viết **trước**.
- Dùng skill `dcna-screen`, `dcna-setting`, `dcna-ui-string`.

**Đầu ra bước lập kế hoạch:** Implementation Plan theo các Task trong `KE-HOACH.md`, liệt kê file sẽ tạo/sửa, test sẽ viết, và kết luận khảo sát VCOM. Chờ tôi duyệt.

Kết thúc bằng báo cáo theo `docs/dcna/antigravity/MAU-BAO-CAO.md`.
