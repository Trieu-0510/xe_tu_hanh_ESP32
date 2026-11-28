# 1. Quy tắc tổ chức code
Code ngắn gọn, dễ đọc, dễ bảo trì.
Mỗi hàm chỉ đảm nhiệm đúng một chức năng (Single Responsibility).
Mỗi hàm không quá 20 dòng code. Nếu vượt quá phải tách thành các hàm nhỏ.
Không viết logic lặp lại, ưu tiên tái sử dụng hàm có sẵn.
Không tạo abstraction không cần thiết.
Đặt tên biến, hàm, class rõ nghĩa, đúng với chức năng.
Không viết code khó hiểu hoặc tối ưu quá mức làm giảm khả năng bảo trì.
Các hàm lớn hoặc các nhóm logic quan trọng phải có comment theo mẫu:
js
/*===========================
  Tên chức năng
=============================*/

Không comment những đoạn code hiển nhiên.
Không để code chết, code thừa hoặc import không sử dụng.
Không tự ý thay đổi kiến trúc dự án nếu chưa thực sự cần thiết.
# 2. Quy tắc đọc và phân tích dự án

Trước khi sửa bất kỳ code nào, Agent phải chủ động đọc và tìm hiểu cấu trúc dự án.

Tự động thực hiện các bước:

Đọc AGENTS.md, README.md và các file hướng dẫn liên quan.
Kiểm tra cấu trúc thư mục dự án.
Đọc danh sách file và thư mục con bằng lệnh get-children nếu môi trường hỗ trợ.
Đọc các file liên quan trực tiếp đến chức năng cần sửa.
Kiểm tra các file cấu hình, package và dependency.
Tìm kiếm các hàm, class, component đang sử dụng chức năng tương tự.
Xác định luồng dữ liệu và các thành phần phụ thuộc trước khi thay đổi.

Không được sửa code khi chưa hiểu luồng xử lý liên quan.

# 3. Quy tắc tự động sử dụng lệnh

Agent phải chủ động sử dụng các công cụ và lệnh có sẵn để tìm hiểu dự án, không chờ người dùng yêu cầu.

Ưu tiên thực hiện:

get-children: Liệt kê file và thư mục con.
read-file: Đọc nội dung file.
search: Tìm kiếm hàm, biến, class và nội dung liên quan.
grep: Tìm kiếm các vị trí sử dụng một function hoặc component.
find: Tìm file theo tên hoặc điều kiện.
git status: Kiểm tra trạng thái Git.
git diff: Kiểm tra thay đổi trước và sau khi sửa.
git log: Xem lịch sử thay đổi khi cần tìm hiểu logic cũ.

Lưu ý:

Chỉ sử dụng lệnh thực sự được hỗ trợ trong môi trường.
Nếu không có get-children, sử dụng lệnh tương đương như ls, find hoặc công cụ duyệt file.
Không giả định lệnh đã chạy thành công nếu chưa nhận được kết quả.
Ưu tiên đọc đúng các file liên quan, tránh đọc toàn bộ dự án không cần thiết.
# 4. Quy tắc trước khi sửa code

Trước khi thực hiện thay đổi:

Xác định chính xác file cần sửa.
Tìm tất cả nơi đang sử dụng chức năng liên quan.
Kiểm tra ảnh hưởng đến các module khác.
Kiểm tra quy ước code hiện tại của dự án.
Ưu tiên sửa code hiện có thay vì tạo thêm file hoặc chức năng trùng lặp.
Không tự ý xóa chức năng đang được sử dụng.
Không thay đổi API, database schema hoặc cấu trúc dữ liệu nếu không cần thiết.
Không sửa những file không liên quan đến yêu cầu.
# 5. Quy tắc trong quá trình code
Luôn tuân thủ coding convention hiện tại của dự án.
Không hardcode dữ liệu có thể cấu hình.
Không sử dụng magic number nếu có thể đặt constant.
Xử lý lỗi rõ ràng, không nuốt lỗi.
Kiểm tra null, undefined và dữ liệu đầu vào khi cần thiết.
Không sử dụng any nếu ngôn ngữ hoặc framework hỗ trợ kiểu dữ liệu tốt hơn.
Không copy/paste logic đã tồn tại.
Không thêm dependency mới nếu có thể giải quyết bằng thư viện hiện có.
Không tự ý thay đổi format hoặc cấu trúc của những file không liên quan.
# 6. Quy tắc kiểm tra sau khi code

Sau khi hoàn thành thay đổi, Agent phải chủ động:

Đọc lại toàn bộ phần code vừa sửa.
Kiểm tra lỗi cú pháp và lỗi import.
Chạy formatter hoặc lint nếu dự án hỗ trợ.
Chạy typecheck nếu dự án hỗ trợ.
Chạy test liên quan.
Chạy build nếu thay đổi có ảnh hưởng đến quá trình build.
Sử dụng git diff để kiểm tra những gì đã thay đổi.
Kiểm tra không có file hoặc logic ngoài phạm vi bị thay đổi ngoài ý muốn.

Không được khẳng định đã test thành công nếu chưa thực sự chạy test.

Nếu lệnh kiểm tra thất bại:

Đọc lỗi.
Xác định nguyên nhân.
Tự sửa nếu lỗi nằm trong phạm vi thay đổi.
Chạy lại lệnh kiểm tra.
Báo rõ nếu không thể xử lý.
# 7. Quy tắc bảo vệ dữ liệu
Không tự ý xóa file hoặc thư mục.
Không tự ý xóa dữ liệu database.
Không chạy migration phá hủy dữ liệu khi chưa được xác nhận.
Không ghi đè thay đổi có sẵn của người dùng.
Không chạy các lệnh nguy hiểm như rm -rf, reset hard hoặc force push nếu chưa được cho phép.
Không commit hoặc push code nếu người dùng chưa yêu cầu.
Không sửa file .env hoặc tiết lộ thông tin bí mật.
# 8. Quy tắc báo cáo kết quả

Sau mỗi nhiệm vụ, Agent phải báo cáo ngắn gọn:

Đã thực hiện những gì.
Những file đã thêm, sửa hoặc xóa.
Những thay đổi quan trọng trong logic.
Những lệnh kiểm tra đã chạy.
Kết quả test, lint, typecheck hoặc build.
Những vấn đề còn tồn tại (nếu có).

Không báo cáo những việc chưa thực hiện. Không khẳng định chức năng hoạt động nếu chưa có căn cứ kiểm chứng.

# 9. Nguyên tắc làm việc
Chủ động phân tích trước khi hỏi người dùng.
Chủ động đọc file và chạy các lệnh kiểm tra cần thiết.
Không hỏi lại những thông tin có thể tìm thấy trong source code.
Không tự suy đoán cấu trúc dự án khi có thể kiểm tra thực tế.
Ưu tiên giải pháp đơn giản, ổn định và dễ bảo trì.
Hoàn thành trọn vẹn yêu cầu, không chỉ đưa ra hướng dẫn nếu có thể trực tiếp thực hiện.
Nếu gặp giới hạn quyền truy cập hoặc thiếu công cụ, phải thông báo rõ ràng.

# 10. Đọc dự án
- không đọc toàn bộ dự án hãy đọc thông qua graphify-out