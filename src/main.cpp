#include <format>
#include <regex>
#include <sstream>
#include <windows.h>
#include <string>
#include <shellapi.h>
#include <winuser.h>
#include <result.h>
#include <wininet.h>

using namespace std::string_literals;

const std::wstring zenBrowserPath = L"C:\\Program Files\\Zen Browser\\zen.exe";
const std::wstring chromePath = L"chrome.exe";
const std::wstring zedPath = L"D:\\Program Files\\Zed\\Zed.exe";

result::Result<std::wstring, std::wstring> wStringEscape(const std::wstring url) {
    enum StateMachine {
        init,
        idle,
        toEscape,
        end,
    };

    auto state = StateMachine::init;
    auto lookupChar = L' ';

    std::wstringstream wss;
    for (const auto c: url) {
        if (state == StateMachine::init) {
            if (c == L' ') continue;
            if (c != L'"' && c != L'\'') {
                lookupChar = L' ';
                wss << c;
            }
            else {
                lookupChar = c;
            }
            state = StateMachine::idle;
        } else if (state == StateMachine::idle) {
            if (c == L'\\') {
                state = StateMachine::toEscape;
            } else if (c == lookupChar) {
                state = StateMachine::end;
            } else {
                wss << c;
            }
        } else if (state == StateMachine::toEscape) {
            wss << c;
            state = StateMachine::idle;
        } else {
            if (c == L' ') continue;
            return result::Err(std::format(L"存在未捕获的字符 {}", c));
        }
    }
    if (state == StateMachine::idle && lookupChar == L' ') state = StateMachine::end;
    if (state != StateMachine::end) {
        return result::Err(L"未知的错误："s);
    }

    return result::Ok(wss.str());
}

std::wstring wUrlDecode(const std::wstring& input) {
    DWORD dwSize = static_cast<DWORD>(input.length() + 1);
    std::vector<wchar_t> buffer(dwSize);

    if (!InternetCanonicalizeUrlW(input.c_str(), buffer.data(), &dwSize, ICU_DECODE | ICU_NO_ENCODE)) {
        if (GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
            buffer.resize(dwSize);
            InternetCanonicalizeUrlW(input.c_str(), buffer.data(), &dwSize, ICU_DECODE | ICU_NO_ENCODE);
        } else {
            return L"";
        }
    }
    return std::wstring(buffer.data());
}

std::wstring wFilterTencentBypass(const std::wstring url) {
    std::wregex pattern(L"^https:\\/\\/c\\.pc\\.qq\\.com\\/middlem\\.html\\?(?:.+&)?pfurl=(https?.+?)(?:&.+)?$");
    std::wsmatch match;
    if (!std::regex_match(url, match, pattern)) {
        return url;
    }

    return wUrlDecode(match[1].str());
}

std::wstring wFilterTencentBypass2(const std::wstring url) {
    std::wregex pattern(L"^https:\\/\\/c\\.pc\\.qq\\.com\\/ios\\.html\\?(?:.+&)?url=(https?.+?)(?:&.+)?$");
    std::wsmatch match;
    if (!std::regex_match(url, match, pattern)) {
        return url;
    }

    return wUrlDecode(match[1].str());
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nShowCmd) {
    std::wstring url = pCmdLine;
    auto res = wStringEscape(url);
    if (res.is_err()) {
        MessageBoxW(NULL, res.take_err_value().c_str(), (L"出错啦！"s).c_str(), MB_ICONEXCLAMATION);
        return 0;
    }
    url = res.take_ok_value();

    if (url.empty()) {
        return 0;
    }

    std::wstring software;
    std::wstring params;
    if (url.find(L"http://", 0) <= 1 || url.find(L"https://", 0) <= 1) {
        if (url.find(L"b23.tv") != std::wstring::npos || url.find(L"bilibili.com") != std::wstring::npos) {
            software = chromePath;
            params = L"--profile-directory=\"Default\" " + url;
        } else {
            software = zenBrowserPath;
            url = wFilterTencentBypass(url);
            url = wFilterTencentBypass2(url);
            params = url;
        }
    } else if (url.find(L"pt-open-zed://", 0) <= 1) {
        auto start_pos = url.find(L"pt-open-zed://", 0);
        auto end_pos = start_pos + 13;
        url = url.replace(start_pos, end_pos, L"");
        if (url.length() < 3) {
            return 0;
        }
        if (url[0] == L'"') {
            url[1] = url[2];
            url[2] = L':';
        } else {
            url[0] = url[1];
            url[1] = L':';
        }
        std::wstring prompt = std::format(L"要在 Zed 打开 {} 吗？", url);
        auto response = MessageBoxW(NULL, prompt.c_str(), (L"小镜"s).c_str(), MB_YESNO | MB_ICONQUESTION);

        if (response != IDYES) {
            return 0;
        }

        software = zedPath;
        params = url;
    } else {
        return 0;
    }

    ShellExecuteW(
        NULL,
        L"open",
        software.c_str(),
        params.c_str(),
        NULL,
        SW_SHOWNORMAL
    );

    return 0;
}
