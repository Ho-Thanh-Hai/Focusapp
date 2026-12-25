#pragma once
#include <string>
#include <vector>
#include <random>

inline const std::vector<std::wstring>& GetMotivationalQuotes() {
    static const std::vector<std::wstring> quotes = {
        L"🔥 30 phút tập trung xuất sắc! Bạn đang tiến gần hơn tới mục tiêu của mình.",
        L"💧 Hãy uống một ngụm nước, thả lỏng vai và tiếp tục giữ vững phong độ nhé!",
        L"🎯 Sự khác biệt giữa thành công và thất bại chính là sự kiên trì từng phút giây.",
        L"✨ Đừng để những cám dỗ ngắn hạn phá hỏng mục tiêu dài hạn của bạn.",
        L"🚀 Mỗi phút bạn vượt qua sự sao nhãng là một lần bạn chiến thắng chính mình.",
        L"💡 Giữ tâm trí trong trẻo, hít sâu một hơi và tập trung vào nhiệm vụ trước mắt.",
        L"🏆 Kỷ luật là cây cầu nối giữa ước mơ và hiện thực. Bạn đang làm rất tốt!",
        L"🌟 Một phiên tập trung chất lượng hơn cả ngày làm việc trong sự xao nhãng.",
        L"💪 Hãy nghĩ về cảm giác tự hào khi bạn hoàn thành toàn bộ công việc hôm nay!",
        L"🧘 Đôi mắt đã làm việc chăm chỉ, hãy chớp mắt vài giây và tiếp tục nào!",
        L"🧠 Bạn đang rèn luyện một bộ não sắc bén và kỷ luật. Tiếp tục phát huy!",
        L"⚡ Tập trung là siêu năng lực trong kỷ nguyên số. Bạn đang làm chủ nó!",
        L"🌱 Từng chút nỗ lực nhỏ hôm nay sẽ tạo nên bước nhảy vọt ngày mai.",
        L"🛡️ Bạn đã vượt qua được những cơn thèm lướt web. Bạn thật kiên cường!",
        L"⏳ Thời gian là tài sản quý giá nhất, cảm ơn bạn đã đầu tư nó cho tương lai."
    };
    return quotes;
}

inline std::wstring GetRandomQuote() {
    const auto& quotes = GetMotivationalQuotes();
    static std::mt19937 rng(static_cast<unsigned int>(std::chrono::system_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<size_t> dist(0, quotes.size() - 1);
    return quotes[dist(rng)];
}
