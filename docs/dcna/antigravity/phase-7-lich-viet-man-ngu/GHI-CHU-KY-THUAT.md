# Ghi chú kỹ thuật Phase 7

## 1. Quan sát từ CrossPink

- Có màn "Lịch Việt" với các khối: ngày dương, **LUNAR DATE**, **LUNAR INFORMATION**, **AUSPICIOUS HOURS**
  (GIỜ HOÀNG ĐẠO), danh sách sự kiện, nhãn "Hoàng Đạo"/"Hắc Đạo", và bản EN có "Auspicious day" / "Inauspicious
  day", tên 24 tiết khí, 12 trực, 12 sao ngày, 10 can, 12 chi.
- Gợi ý điều khiển: chạm ô tháng/năm để đổi; phím cạnh đổi tháng/năm; giữ −/+ để chạy nhanh.
- Màn ngủ: "Hiển thị bảng lịch Việt", "Hiển thị bảng thống kê đọc", "Hiển thị ngẫu nhiên một trích đoạn
  đã lưu", "Ảnh bìa + Thống kê đọc" (tiến độ và mục tiêu trên ảnh bìa), "Hiển thị bìa trên nền tùy chỉnh",
  "Ghép ngẫu nhiên 15–25 bìa sách trong thư viện". Khóa cài đặt `recentSleepImages/Pos/Fill`,
  `lastClippingSleepHash`, `confirmEmptySleepSource`.
- Dòng trạng thái màn ngủ: tối đa 64 ký tự, 2 dòng, cỡ chữ kiểm tra theo nội dung và màn hình.
- Chưa có ngày tin cậy: CrossPink hỏi có tiếp tục dùng màn ngủ mặc định trong lúc chờ không.

## 2. Bảng mốc âm lịch để test (UTC+7)

| Năm | Mùng 1 Tết (dương lịch) | Ghi chú |
|---|---|---|
| 1985 | 21/01/1985 | Trung Quốc 20/02/1985: kiểm múi giờ |
| 2007 | 17/02/2007 | Trung Quốc 18/02/2007 |
| 2020 | 25/01/2020 | năm có tháng 4 nhuận |
| 2021 | 12/02/2021 | |
| 2022 | 01/02/2022 | |
| 2023 | 22/01/2023 | năm có tháng 2 nhuận |
| 2024 | 10/02/2024 | Giáp Thìn |
| 2025 | 29/01/2025 | Ất Tỵ, tháng 6 nhuận |
| 2026 | 17/02/2026 | Bính Ngọ |
| 2027 | 06/02/2027 | Đinh Mùi |
| 2028 | 26/01/2028 | tháng 5 nhuận |

Bảng đã được kiểm bằng một bản tính độc lập ngày 10/12/2026 (khớp cả 11 năm, chênh lệch 1985 với múi giờ
UTC+8, và các tháng nhuận 2020/2023/2025/2028). Agent vẫn **phải kiểm lại** với ít nhất một nguồn tra cứu độc lập trước khi đưa vào test, và ghi
nguồn vào báo cáo. Nếu nguồn nào đó lệch, dừng lại báo chủ dự án.

## 3. Công thức

- Ngày Julian (JDN) từ dương lịch Gregory: công thức số nguyên chuẩn (Fliegel–Van Flandern).
- Trăng mới (sóc) và kinh độ Mặt Trời: Meeus, *Astronomical Algorithms*, chương 49 (phases of the Moon) và
  chương 25 (solar coordinates, độ chính xác thấp là đủ). Tính theo giờ **UTC+7**.
- Quy tắc lịch âm Việt Nam: tháng bắt đầu ở ngày có sóc; tháng 11 âm là tháng chứa Đông chí; năm có 13
  tháng thì tháng nhuận là tháng đầu tiên (sau tháng 11) không chứa trung khí.
- Can chi:
  - ngày: `can = (jd + 9) % 10`, `chi = (jd + 1) % 12` (0 = Giáp / Tý);
  - năm âm `y`: `can = (y + 6) % 10`, `chi = (y + 8) % 12`;
  - tháng âm `m` của năm `y`: `can = (y * 12 + m + 3) % 10`, chi tháng Giêng là Dần (`chi = (m + 1) % 12`);
    tháng nhuận lấy can chi của tháng trước nó.
- Giờ hoàng đạo theo chi của ngày (mỗi giờ chi là 2 tiếng, giờ Tý 23–1 giờ):

| Chi ngày | 6 giờ hoàng đạo |
|---|---|
| Tý, Ngọ | Tý, Sửu, Mão, Ngọ, Thân, Dậu |
| Sửu, Mùi | Dần, Mão, Tỵ, Thân, Tuất, Hợi |
| Dần, Thân | Tý, Sửu, Thìn, Tỵ, Mùi, Tuất |
| Mão, Dậu | Tý, Dần, Mão, Ngọ, Mùi, Dậu |
| Thìn, Tuất | Dần, Thìn, Tỵ, Thân, Dậu, Hợi |
| Tỵ, Hợi | Sửu, Thìn, Ngọ, Mùi, Tuất, Hợi |

- Sao ngày (12 thần, thứ tự): Thanh Long, Minh Đường, Thiên Hình, Chu Tước, Kim Quỹ, Kim Đường (Bảo
  Quang), Bạch Hổ, Ngọc Đường, Thiên Lao, Nguyên Vũ, Tư Mệnh, Câu Trần. Hoàng Đạo: Thanh Long, Minh Đường,
  Kim Quỹ, Kim Đường, Ngọc Đường, Tư Mệnh. Ngày khởi Thanh Long theo tháng: tháng 1 và 7 → ngày Tý; 2 và 8 →
  Dần; 3 và 9 → Thìn; 4 và 10 → Ngọ; 5 và 11 → Thân; 6 và 12 → Tuất; các ngày sau đi tiếp theo thứ tự.
- Trực: Kiến rơi vào ngày có chi trùng chi của tháng, rồi đi tiếp Trừ, Mãn, Bình, Định, Chấp, Phá, Nguy,
  Thành, Thu, Khai, Bế.

Hai bảng sao/trực trên là quy tắc phổ biến nhưng các lịch khác nhau ở chỗ "tháng" là tháng âm hay tháng
tiết khí. Task 7.3 bắt buộc so với hai lịch vạn niên và chọn theo kết quả so.

## 4. Danh sách ngày lễ (chủ dự án duyệt trước khi agent code)

**Dương lịch:** 1/1 Tết Dương lịch · 9/1 Ngày Học sinh, Sinh viên Việt Nam · 3/2 Thành lập Đảng Cộng sản
Việt Nam · 14/2 Lễ Tình nhân · 27/2 Ngày Thầy thuốc Việt Nam · 8/3 Quốc tế Phụ nữ · 20/3 Quốc tế Hạnh phúc ·
26/3 Thành lập Đoàn TNCS Hồ Chí Minh · 1/4 Cá tháng Tư · 30/4 Giải phóng miền Nam · 1/5 Quốc tế Lao động ·
7/5 Chiến thắng Điện Biên Phủ · 19/5 Sinh nhật Chủ tịch Hồ Chí Minh · 1/6 Quốc tế Thiếu nhi · 21/6 Ngày Báo
chí Việt Nam · 28/6 Ngày Gia đình Việt Nam · 11/7 Ngày Dân số Thế giới · 27/7 Ngày Thương binh, Liệt sĩ ·
28/7 Thành lập Công đoàn Việt Nam · 19/8 Cách mạng tháng Tám · 2/9 Quốc khánh · 1/10 Quốc tế Người cao tuổi ·
10/10 Giải phóng Thủ đô · 13/10 Ngày Doanh nhân Việt Nam · 20/10 Ngày Phụ nữ Việt Nam · 9/11 Ngày Pháp luật
Việt Nam · 18/11 Ngày truyền thống MTTQ Việt Nam · 19/11 Quốc tế Nam giới · 20/11 Ngày Nhà giáo Việt Nam ·
23/11 Thành lập Hội Chữ thập đỏ Việt Nam · 24/11 Ngày Văn hóa Việt Nam · 1/12 Ngày Thế giới phòng chống
AIDS · 19/12 Ngày Toàn quốc kháng chiến · 22/12 Thành lập QĐND Việt Nam · 24/12 Đêm Giáng sinh · 25/12 Lễ
Giáng sinh.

**Theo quy tắc:** Ngày của Mẹ (Chủ nhật thứ hai tháng 5) · Ngày của Cha (Chủ nhật thứ ba tháng 6).
**Theo tiết khí:** Thanh minh · Đông chí (ngày bắt đầu tiết).

**Âm lịch:** 1/1, 2/1, 3/1 Tết Nguyên đán (mồng 1, 2, 3 Tết) · 9/1 Vía Ngọc Hoàng · 10/1 Vía Thần Tài ·
15/1 Tết Nguyên tiêu · 19/2 Vía Quan Thế Âm Bồ Tát · 3/3 Tết Hàn thực, Giỗ Thánh Mẫu Liễu Hạnh · 10/3 Giỗ Tổ
Hùng Vương · 15/4 Lễ Phật đản · 5/5 Tết Đoan ngọ · 7/7 Lễ Thất tịch · 13/7 Vía Đại Thế Chí Bồ Tát · 15/7 Lễ
Vu Lan · 15/8 Tết Trung thu · 20/8 Giỗ Đức Thánh Trần · 9/9 Tết Trùng cửu · 10/10 Tết Thường tân · 15/10 Tết
Hạ nguyên · 17/11 Vía Phật A Di Đà · 23/12 Ông Công, Ông Táo · mồng 1 và rằm các tháng còn lại.

Danh sách lấy theo tên lễ quan sát được trong CrossPink; ngày tháng là ngày lễ phổ thông. Những ngày tín
ngưỡng (vía) có nơi ghi khác: chủ dự án sửa danh sách này trước khi giao phase.

## 5. Bố cục màn ngủ Lịch Việt (M4P dọc)

```
┌──────────────────────────────┐
│  THỨ NĂM            12/2026  │
│                              │
│             10               │   ← số rất to (font lớn nhất của giao diện, có thể vẽ phóng to)
│                              │
│ ┌──────────────────────────┐ │
│ │ ÂM LỊCH  2/11            │ │
│ │ Ngày Mậu Ngọ · Tháng Canh│ │
│ │ Tý · Năm Bính Ngọ        │ │
│ │ Tiết Đại tuyết · (sao)   │ │
│ └──────────────────────────┘ │
│ GIỜ HOÀNG ĐẠO                │
│ Tý 23–1 · Sửu 1–3 · …        │
│ Sự kiện: …                   │
│ Chuỗi 12 ngày đọc            │
│ ─ dòng trạng thái màn ngủ ─  │
└──────────────────────────────┘
```
(Số liệu trong hình là của ngày 10/12/2026, đã kiểm bằng một bản tính độc lập: mùng 2 tháng 11 âm,
ngày Mậu Ngọ, tháng Canh Tý, năm Bính Ngọ, tiết Đại tuyết. Dùng được làm thêm một mốc test.)

- Vẽ đen trắng, không cần xám. Số ngày to: dùng font lớn nhất có sẵn; nếu không đủ to thì phóng 2× bằng
  bitmap (ghi cách làm vào báo cáo), không thêm font mới (tốn flash).

## 6. Chọn ngẫu nhiên

- Dùng `esp_random()` (đã có trong ESP-IDF), không dùng `rand()` chưa seed.
- Ghép bìa: chọn ngẫu nhiên không lặp bằng Fisher–Yates trên mảng chỉ số (tối đa vài trăm sách, cấp phát
  một lần trong PSRAM rồi giải phóng).
