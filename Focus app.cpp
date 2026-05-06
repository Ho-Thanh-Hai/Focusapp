// Focus app.cpp : This file contains the 'main' function. Program execution begins and ends there.

#include <iostream>
#include <windows.h> //thư viện điều khiển window
#include <string> //thư viện xâu chuỗi
#include <vector>    
#include <algorithm>

using namespace std;

string toLower(string s) { //Hàm này để chuyển một chuỗi thành chữ thường
	transform(s.begin()/*bắt đầu ở đâu(chữ cái đầu) */ , s.end()/*Kết thúc ở đâu ( chữ cái cuối) */, s.begin()/*lưu ở đâu( chỗ này nghĩa là tolower xong thì ở đâu?, để ngay vị trí đầu tiên luôn*/, ::tolower)/*Làm gì ( ép về chữ thường hết)*/;
	return s;
}

void DongTab() { //Hàm này để đóng tab hiện tại bằng cách giả lập tổ hợp phím Ctrl + W
	keybd_event(VK_CONTROL, 0, 0, 0); // Nhấn phím Ctrl
	keybd_event('W', 0, 0, 0); // Nhấn phím W
	keybd_event('W', 0, KEYEVENTF_KEYUP, 0); // Thả phím W
	keybd_event(VK_CONTROL, 0, KEYEVENTF_KEYUP, 0); // Thả phím Ctrl
}

int main()
{
	vector<string> blacklist = { "facebook", "twitter", "instagram", "tiktok" }; // Danh sách các trang web bị chặn

	while (true)
	{
		HWND handle = GetForegroundWindow();
		if (handle != NULL) {
			char title[256];

			// Lấy tiêu đề của cửa sổ hiện tại tức là handle trên kia giờ gán là title
			GetWindowTextA(handle, title, sizeof(title)); //sizeof là kích thước của mảng title( là để báo cho hệ thống biết giới hạn mảng)
			string windowTitle = toLower(string(title)); // Chuyển tiêu đề cửa sổ thành chữ thường để so sánh

			//đây là vòng lặp để kiểm tra các từ trong blacklist xem có xuất hiện trong tiêu đề cửa sổ hay không
			for (const string& badwords : blacklist)/*đoạn này là vòng lặp để kiểm tra từng từ trong blacklist*/ {
				if (windowTitle.find(badwords) != string::npos)/*đoạn này là trên tiêu đề nếu tìm thấy những từ trong blacklist là những badwords ( cơ chế là npos là no position nghĩa là không tìm thấy, mà khác với không là có -> có tìm thấy) */ {
					cout << "May dang xem:" << badwords << endl;
					cout << "Nhin cai dit con me, lam viec di" << endl;
					DongTab(); // Gọi hàm đóng tab
					break;
				}
			}
		}
		
		Sleep(1000); // Tạm dừng chương trình trong 1 giây trước khi tiếp tục vòng lặp
	}
	return 0;
}

// Run program: Ctrl + F5 or Debug > Start Without Debugging menu
// Debug program: F5 or Debug > Start Debugging menu

// Tips for Getting Started: 
//   1. Use the Solution Explorer window to add/manage files
//   2. Use the Team Explorer window to connect to source control
//   3. Use the Output window to see build output and other messages
//   4. Use the Error List window to view errors
//   5. Go to Project > Add New Item to create new code files, or Project > Add Existing Item to add existing code files to the project
//   6. In the future, to open this project again, go to File > Open > Project and select the .sln file
