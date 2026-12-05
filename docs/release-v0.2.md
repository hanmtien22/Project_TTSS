# Dự thảo ghi chú v0.2 · Phần A2

- Có bốn chương trình nhân ma trận với giao diện chọn kernel dùng chung.
  OpenMP hỗ trợ phân theo hàng khối và theo từng khối đầu ra.
- MPI Cannon phát khối, căn chỉnh, dịch vòng giữa các lượt rồi gom kết
  quả. Kích thước không chia hết cạnh lưới được đệm và trả lại đúng
  kích thước gốc. Hybrid chạy OpenMP bên trong từng rank.
- Đã đối chiếu ma trận kết quả với tuần tự, thử 1/4/9 rank, từ chối 2
  rank, kiểm Hybrid 4×1 và 4×2, thử thêm n = 1000 ở 4 và 9 rank.
- Tham chiếu [PR #6](https://github.com/hanmtien22/Project_TTSS/pull/6) cho
  bản tuần tự và [PR #8](https://github.com/hanmtien22/Project_TTSS/pull/8)
  cho các bản song song.

Phạm vi ghi chú này là A2. Nhóm đối chiếu với bản tích vô hướng và mốc
kernel trên commit được chọn trước khi gắn tag.
