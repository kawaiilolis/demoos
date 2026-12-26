DEMO-OS 2.0 — Hệ điều hành "Demo" 32-bit chạy trong máy ảo
============================================================

DemoOS 2.0 là một hệ điều hành nhỏ do tự viết bằng hợp ngữ (assembly),
chạy thẳng trên phần cứng ảo QEMU — không cần Windows / DOS / Linux.

Bản 2.0 là một bước nâng cấp lớn so với bản 1 (320x200, chỉ bàn phím):
Đồ họa 32-bit sắc nét 1280x800, chuột thật, cửa sổ kéo/thu/đóng,
menu Start, đồng hồ lớn giữa màn hình, nghe nhạc, gõ lệnh Terminal,
chỉnh Settings — mang dáng dấp một hệ điều hành đúng nghĩa.

------------------------------------------------------------
CÁCH CHẠY
------------------------------------------------------------
  - Cần cài QEMU (qemu-system-i386). Nháy đúp vào file "Demo OS.bat"
    trong thư mục dự án (hoặc bản sao trên Desktop).
  - Một cửa sổ QEMU hiện ra, vùng vẽ đúng 1280x800 ở tỉ lệ 1:1
    (nét, không mờ như cách phóng to cũ).
  - Âm thanh: trình mở tự bật loa PC speaker qua SDL (hoặc
    DirectSound). Nếu máy không có thiết bị âm thanh, chương trình
    vẫn chạy bình thường (im lặng).
  - Đóng cửa sổ QEMU = tắt Demo OS. Không ảnh hưởng gì đến Windows thật.

------------------------------------------------------------
CÁCH DÙNG
------------------------------------------------------------
  - Di chuột: con trỏ trong DemoOS đi theo con trỏ chuột thật, theo đúng
    tỉ lệ cửa sổ (không cần bấm để "grab" chuột). Con trỏ Windows vẫn tự
    do ra vào cửa sổ; bấm vào cửa sổ QEMU một lần để bàn phím nhận phím.
  - Cột icon bên trái màn hình: click vào để mở ứng dụng.
  - Nút Start (góc dưới-trái, thanh panel): mở menu gồm các ứng dụng,
    Restart và Shut Down.
  - Cửa sổ:
      * Kéo thanh tiêu đề để di chuyển.
      * Nút  _  : thu nhỏ cửa sổ.
      * Nút  X  : đóng cửa sổ.
      * Click lại icon / mục menu của một app đang mở: cửa sổ được
        khôi phục và đưa lên focus (không mở trùng).
  - Bàn phím: phím được gõ vào CỬA SỔ ĐANG HOẠT ĐỘNG (cửa sổ vừa
    click / vừa mở). Terminal nhận chữ để gõ lệnh; Settings nhận
    các phím mũi tên.
  - Giữa màn hình nền là đồng hồ LỚN: giờ:phút (số to), giây (xanh),
    bên dưới là ngày tháng đầy đủ (ví dụ "Saturday, 26 December 2026").
    Cửa sổ che lên đồng hồ; đóng/ thu cửa sổ là đồng hồ hiện lại.
  - Thanh panel có đồng hồ nhỏ chạy theo giờ thật (đồng bộ với nhau).

------------------------------------------------------------
CÁC ỨNG DỤNG
------------------------------------------------------------
  - Terminal  : cửa sổ dòng lệnh 60x20, gõ bằng bàn phím thật.
                Các lệnh:
                  help       danh sách lệnh
                  clear      xoá màn hình
                  echo TEXT  in ra TEXT (giữ nguyên chữ hoa/thường)
                  date       ngày hiện tại
                  time       giờ hiện tại
                  ver        phiên bản hệ điều hành
                  ls         liệt kê ứng dụng
                  whoami     người dùng hiện tại
                  uptime     thời gian đã chạy
                  reboot     khởi động lại desktop
                Hỗ trợ Backspace, Shift, Caps Lock; nội dung tự cuộn
                khi dài quá 20 dòng.
  - Paint     : vẽ bằng chuột! Bảng màu 12 màu + nút CLR (xoá),
                nét vẽ 6x6, chọn màu là vẽ ngay. Kéo chuột = vẽ.
  - Music     : trình phát chip-tune với DANH SÁCH 4 BÀI:
                  Sunrise, Moonlight, Neon Drive, Lullaby.
                Click vào từng dòng để chọn bài (bài đang chọn có
                vạch sáng bên trái); nút PAUSE/PLAY để tạm dừng;
                visualizer 32 thanh màu nhảy theo nhạc.
                Nhạc phát bằng loa máy thật (PIT channel 2 -> PC
                speaker) và vẫn chạy khi minimise cửa sổ; đóng cửa
                sổ = tắt tiếng.
  - Demos     : 3 hiệu ứng cổ điển của phòng demo:
                  STARS  - sao bắn toé từ tâm màn hình (warp),
                  PLASMA - màu cầu vồng chuyển động,
                  BALLS  - các quả bóng nảy,
                chọn cảnh bằng 3 nút phía dưới cửa sổ.
  - Settings  : tuỳ chỉnh desktop, áp dụng ngay lập tức:
                  * Wallpaper: Midnight (tím đêm) / Ocean (xanh biển) /
                    Sunset (cam hoàng hôn).
                  * Desktop clock: On / Off (ẩn/hiện đồng hồ lớn).
                  * Animations: On / Off (tạm đứng hình Demos/Music).
                Điều khiển bằng chuột (click ô chọn) hoặc bàn phím:
                Up/Down chọn dòng, Left/Right đổi giá trị.
                Thiết lập được giữ đến khi Restart / tắt máy.
  - About     : giới thiệu DemoOS 2.0.

------------------------------------------------------------
CẤU TRÚC THƯ MỤC
------------------------------------------------------------
  os.img         "đĩa mềm" ảo chứa hệ điều hành (để khởi động)
  boot.asm       stage 1 (512 byte): nạp kernel, tự nhận geometry đĩa mềm
  kernel.asm     kernel 32-bit: khởi tạo phần cứng, gọi các module
  defs.inc       hằng số + macro vẽ
  video.inc      vẽ cơ bản: fill_rect, draw_text, draw_text_clock,
                 sprite_blit, draw_line, blit_rect
  core.inc       VBE, định thời PIT, loa, chuột, hàng đợi bàn phím,
                 đọc RTC (giờ + ngày tháng), dịch phím
  intr.inc       IDT + PIC + xử lý ngắt IRQ0 (timer) / IRQ1 (bàn phím) /
                 IRQ12 (chuột)
  gui.inc        desktop, đồng hồ lớn, cửa sổ, menu Start, Settings/
                 wallpaper, compositor, vòng lặp vẽ chính
  apps.inc       nội dung các ứng dụng (Terminal, Paint, Music + 4 bài
                 nhạc, Demos, Settings, About)
  gen_assets.py  sinh font / icon / con trỏ / bảng phím (keymap.asm)
  keymap.asm     bảng scancode -> ký tự (thường + Shift), tự sinh
  sine.asm       bảng sin dùng cho màu / hiệu ứng
  build.ps1      build (NASM -> os.img)
  launch.ps1     mở QEMU kèm âm thanh, căn cửa sổ 1280x800 giữa màn hình
  Demo OS.bat    lối tắt cho Windows: gọi launch.ps1
  font_*.bin, icons*.bin, cursor.bin  asset đã sinh

------------------------------------------------------------
KỸ THUẬT (tóm tắt)
------------------------------------------------------------
  - Hợp ngữ x86 32-bit (protected mode, địa chỉ phẳng), hợp dịch NASM.
    Kernel ~274 KB nạp từ đĩa mềm ảo (boot sector tự nạp theo sector).
  - Đồ họa: Bochs VBE linear framebuffer 1280x800x32 — pixel-perfect.
  - Input: bàn phím PS/2 qua NGẮT IRQ1 — IRQ1 đưa scancode + trạng thái
    Shift/Caps/Ctrl vào hàng đợi vòng 64 mục; vòng lặp chính lấy phím ra
    và dịch thành ký tự ASCII (hoặc mã đặc biệt cho Enter/Backspace/mũi
    tên). Chuột dùng thiết bị "vmmouse" (toạ độ tuyệt đối của QEMU qua
    cổng vmport 0x5658): con trỏ guest khớp thẳng với con trỏ host, không
    cần QEMU chiếm (grab) chuột nên không bao giờ bị kẹt hay lệch; nếu
    máy ảo không có vmmouse thì tự quay về chuột PS/2 IRQ12.
  - Font / icon / con trỏ: bitmap tự sinh. Chữ được vẽ khử răng cưa
    (antialiasing) với glyph 4-bit alpha pha lên nền nên sắc nét, không bị
    vỡ nét: UI = Segoe UI Semibold 16px; tiêu đề = Bold 17px; terminal =
    Consolas 16px; đồng hồ lớn = Bold 112px (font_clock.bin); ngày =
    Semibold 20px (font_date.bin). Icon/con trỏ dùng sprite pha.alpha.
  - Vòng lặp sự kiện "ngủ" bằng HLT: CPU thức dậy khi có chuột/bàn phím
    hoặc tick 60 Hz của PIT channel 0 (IRQ0) -> idle gần như không tốn CPU.
  - Compositor theo VÙNG HƯ HẠI (damage rect): mỗi thay đổi chỉ đánh dấu
    hình chữ nhật bị ảnh hưởng; vùng đó được dựng theo thứ tự: nền tĩnh
    BG_BASE -> đồng hồ lớn giữa màn hình -> cửa sổ -> menu Start -> đồng
    hồ panel -> LFB. Kéo cửa sổ mượt ~60 fps.
  - Con trỏ: save-under (cursor_bg) — ẩn trước khi vẽ lại, hiện sau cùng,
    nên chỉ cần 1 buffer màn hình (LFB) + 1 buffer nền tĩnh.
  - Nền tĩnh (hình nền + icon desktop + panel) vẽ lại khi đổi Wallpaper
    trong Settings.
  - Đồng hồ thật đọc từ RTC (kể cả ngày/tháng/thứ), cập nhật mỗi giây qua
    damage rect nhỏ; QEMU chạy với -rtc base=localtime nên hiển thị đúng
    giờ máy thật. Lưu ý: RTC của QEMU trả mọi thanh ghi giờ/ngày ở dạng
    BCD (dù thanh ghi B báo DM=1), nên kernel luôn giải mã BCD và chờ hết
    cờ UIP trước khi đọc. Khi tắt Desktop clock thì vùng này không vẽ nữa.
  - Nhạc chip-tune: dữ liệu nốt (số chia PIT + độ dài theo tick 60 Hz)
    cho 4 bài, phát bằng PIT channel 2 -> PC speaker thật. QEMU được bật
    -machine pcspk-audiodev=snd0 -audiodev sdl,id=snd0 để tiếng loa đi ra
    loa thật của máy; dữ liệu âm thanh đã được kiểm chứng bằng cách ghi
    ra file WAV (đúng tần số các nốt).
  - Restart = khởi động lại mềm trong guest (xoá cửa sổ, dừng nhạc, xoá
    màn hình Terminal, vẽ lại desktop) — KHÔNG reset phần cứng, nên chuột
    và bàn phím vẫn hoạt động bình thường ngay sau đó.

------------------------------------------------------------
Tự build lại (tuỳ chọn)
------------------------------------------------------------
  Repo đã kèm sẵn os.img nên chỉ cần QEMU là chạy được ngay.
  Muốn build lại từ mã nguồn: cần NASM (trong PATH hoặc
  C:\Program Files\NASM), rồi chạy trong thư mục dự án:
      powershell -ExecutionPolicy Bypass -File build.ps1
  Nó sẽ tạo lại os.img từ mã nguồn.
  Muốn sinh lại font/icon/keymap (cần Python + Pillow):
      python gen_assets.py
  rồi build lại như trên.
