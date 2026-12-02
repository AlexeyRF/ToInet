#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define SECURITY_WIN32

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <shellapi.h>
#include <security.h>
#include <schannel.h>

#include <string>
#include <vector>
#include <map>
#include <set>
#include <thread>
#include <mutex>
#include <atomic>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "secur32.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

static const wchar_t* kWndClass = L"ToInetByeDPITesterClass";

// Custom window messages from worker thread
#define WM_TEST_PROGRESS    (WM_APP + 1)
#define WM_TEST_STRAT_DONE  (WM_APP + 2)
#define WM_TEST_FINISHED    (WM_APP + 3)

// Control IDs
#define IDC_EDIT_PATH       101
#define IDC_BTN_BROWSE      102
#define IDC_EDIT_SNI        103
#define IDC_EDIT_PORT       104
#define IDC_EDIT_CONC       105
#define IDC_EDIT_TIMEOUT    106
#define IDC_EDIT_DELAY      107

#define IDC_LV_DOMAINS      110
#define IDC_EDIT_NEWDOM     111
#define IDC_BTN_ADDDOM      112
#define IDC_BTN_REMDOM      113
#define IDC_BTN_RESETDOM    114
#define IDC_BTN_ADDYT       115
#define IDC_BTN_ONLYYT      116

#define IDC_BTN_START       120
#define IDC_BTN_STOP        121
#define IDC_PROGRESS        122
#define IDC_LBL_STATUS      123
#define IDC_TABS            124

#define IDC_LV_RESULTS      130
#define IDC_LV_DETAILS      131
#define IDC_BTN_APPLY       132
#define IDC_BTN_COPY        133
#define IDC_BTN_AI_QUICK    134

#define IDC_LBL_ML_STATUS   140
#define IDC_LBL_ML_FACTORS  141
#define IDC_BTN_ML_TRAIN    142
#define IDC_BTN_ML_GEN      143
#define IDC_LV_AI           144
#define IDC_BTN_AI_ADDQ     145
#define IDC_BTN_AI_APPLY    146

// ============================================================================
// Embedded Default Lists
// ============================================================================
static const char* kDefaultStrategies[] = {
    "--dpi-desync=fake,split2 --dpi-desync-split-pos=midsld --dpi-desync-fake-tls=google --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,split2 --dpi-desync-split-pos=midsld --dpi-desync-fake-tls=kyber --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,disorder2 --dpi-desync-split-pos=1 --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,split2 --dpi-desync-split-pos=sniext --dpi-desync-fake-tls=google --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,multisplit --dpi-desync-split-pos=1,midsld --dpi-desync-fake-tls=kyber --dpi-desync-ttl=4 --quic-drop",
    "--dpi-desync=fakedsplit --dpi-desync-split-pos=midsld --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,tlsrec --dpi-desync-split-pos=midsld --dpi-desync-fake-tls=google --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=tlsrec --dpi-desync-split-pos=midsld --quic-drop",
    "--dpi-desync=fake,disorder2 --dpi-desync-split-pos=midsld --dpi-desync-fake-tls=google --dpi-desync-ttl=2 --quic-drop",
    "--dpi-desync=fake,split2 --dpi-desync-split-pos=sni --dpi-desync-fake-tls=rutracker --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,multisplit --dpi-desync-split-pos=1,sniext,midsld --dpi-desync-fake-tls=google --dpi-desync-ttl=3 --quic-drop",
    "--dpi-desync=fake,disorder --dpi-desync-split-pos=sniext --dpi-desync-fake-tls=kyber --dpi-desync-ttl=3 --quic-drop",
    "-s midsld -f midsld -r midsld -t 3 --quic-drop",
    "-s sniext -f 1 -r sniext -t 4 --quic-drop",
    "-d midsld -f 1 -t 3 --quic-drop",
    "-f-200 -Qr -s3:5+sm -a1 -As -d1 -s4+sm -s8+s -f-300 -d6+s -a1 -At,r,s -o2 -f-30 -As -r5 -Mh -r6+s -f-250 -s2:7+s -s3:6+sm -a1 -At,r,s -s3:5+sm -s6+s -s7:9+s -q30+sm -a1",
    "-d1 -d3+s -s6+s -d9+s -s12+s -d15+s -s20+s -d25+s -s30+s -d35+s -r1+s -a1 -As -d1 -d3+s -s6+s -d9+s -s12+s -d15+s -s20+s -d25+s -s30+s -d35+s -a1",
    "-q2 -s2 -s3+s -r3 -s4 -r4 -s5+s -r5+s -s6 -s7+s -r8 -s9+s -Qr -Mh,d,r -a1 -At,r -s2+s -r2 -d2 -s3 -r3 -r4 -s4 -d5+s -r5 -d6 -s7+s -d7 -a1",
    "-o1 -d1 -a1 -At,r,s -s1 -d1 -s5+s -s10+s -s15+s -s20+s -r1+s -a1 -As -s1 -d1 -s5+s -s10+s -s15+s -s20+s -a1",
    "-n {sni} -Qr -f-204 -s1:5+sm -a1 -As -d1 -s3+s -s5+s -q7 -a1 -As -o2 -f-43 -a1 -As -r5 -Mh -s1:5+s -s3:7+sm -a1",
    "-n {sni} -Qr -f-205 -a1 -As -s1:3+sm -a1 -As -s5:8+sm -a1 -As -d3 -q7 -o2 -f-43 -f-85 -f-165 -r5 -Mh -a1",
    "-d1+s -s50+s -a1 -As -f20 -r2+s -a1 -At -d2 -s1+s -s5+s -s10+s -s15+s -s25+s -s35+s -s50+s -s60+s -a1",
    "-o1 -a1 -At,r,s -f-1 -a1 -At,r,s -d1:11+sm -a1 -At,r,s -n {sni} -Qr -f1 -d1:11+sm -s1:11+sm -a1",
    "-d1 -s1 -q1 -a1 -Ar -s5 -o1+s -d3+s -s6+s -d9+s -s12+s -d15+s -s20+s -d25+s -s30+s -d35+s -a1",
    "-f1+nm -t6 -a1 -As -n {sni} -Qr -s1:6+sm -a1 -As -s5:12+sm -a1 -As -d3 -q7 -r6 -Mh -a1",
    "-d1 -s1+s -d3+s -s6+s -d9+s -s12+s -d15+s -s20+s -d25+s -s30+s -d35+s -a1",
    "-d1 -s1+s -d1+s -s3+s -d6+s -s12+s -d14+s -s20+s -d24+s -s30+s -a1",
    "-o1 -a1 -At,r,s -f-1 -a1 -Ar,s -o1 -a1 -At -r1+s -f-1 -t6 -a1",
    "-d1 -s1+s -s3+s -s6+s -s9+s -s12+s -s15+s -s20+s -s30+s -a1",
    "-f1 -t5 -n {sni} -q3+h -Qr -f2 -q1 -r1+s -t15 -q1 -o2 -a1",
    "-n {sni} -d2:5:2+h -f-3 -r2+sm -o2 -o50+s -r2+s -f-4 -a1",
    "-f-1 -Qr -s1+sm -d3+s -s5+sm -o2 -a1 -As -r1+s -d8+s -a1",
    "-r-1+s -o20+sm -s3:7+sm -d5:3+sm -f300+s -Qr -f-1 -a1",
    "-o2 -O4 -s1 -q1 -a1 -Ar -s5 -o1+s -f1+s -r20+s -a1",
    "-o1 -r-5+se -a1 -At,r,s -d1 -n {sni} -Qr -f-1 -a1",
    "--fake -1 --ttl 8 --split 1+s --disorder 3+s -a1",
    "-n {sni} -Qr -f6+nr -d2 -d11 -f9+hm -o3 -t7 -a1",
    "-r5+s -s25+s -a1 -At,r,s -s50 -r5+s -s50+s -a1",
    "-d1 -d3+s -s6+s -d9+s -s20+s -d25+s -s30+s -a1",
    "-d9+s -q20+s -s25+s -t5 -a1 -At,r,s -r1+h -a1",
    "-q1+s -s29+s -s30+s -s14+s -o5+s -f-1 -a1",
    "-d1 -s1+s -r1+s -e1 -m1 -o1+s -f-1 -t2 -a1",
    "-d1 -o1 -a1 -Ar -o1 -a1 -At -f-1 -r1+s -a1",
    "-d1 -s4 -d8 -s1+s -d5+s -s10+s -d20+s -a1",
    "-f-1 -n {sni} -Qr -s2+s -r3 -o20 -t4 -a1",
    "-n {sni} -Qr -d5+sm -f3+sm -o2 -t4 -a1",
    "-o1 -a1 -Ar -q1 -a1 -At -f-1 -r1+s -a1",
    "-q1 -a1 -Ar -o1 -a1 -At -f-1 -r1+s -a1",
    "-s4+s -r9+s -Qr -n {sni} -a1",
    "-o1 -d1 -r1+s -s1+s -d3+s -a1",
    "-q1+s -s29+s -o5+s -f-1 -a1",
    "-n {sni} -Qr -m2 -f-1 -d7 -a1",
    "-d1 -s1+s -r1+s -f-1 -t8 -a1",
    "-o1 -a1 -An -f1+nm -t6 -a1",
    "-n {sni} -Qr -f-1 -r1+s -a1",
    "-n {sni} -Qr -d1:3 -f-1 -a1",
    "-s1 -d3+s -a1 -At -r1+s -a1",
    "-f-1 -t8 -n {sni} -s1+s -a1",
    "-n {sni} -Qr -d1 -f-1 -a1",
    "-f64+se -n {sni} -t5 -a1",
    "-o1 -a1 -At,r,s -d1 -a1",
    "-d1+s -o2 -s5 -r5 -a1",
    "-r8 -o2 -s7 -q4+s -a1",
    "-o1 -f-1 -r-5+se -a1",
    "-d6+s -q4+hm -o2 -a1",
    "-s5+s -s35+s -m4 -a1",
    "-f-1+sm -t7 -m2 -a1",
    "-o1 -r-5+se -a1",
    "-o1+s -d3+s -a1",
    "-o1 -s4 -s6 -a1",
    "-q1 -r25+s -a1",
    "-d1 -s3+s -a1",
    "-o3 -d7 -a1",
    "-d7 -s2 -a1"
};

static const char* kGeneralSites[] = {
    "rutracker.org", "nyaa.si", "rutor.org", "nnmclub.to", "speedtest.net"
};

static const char* kYoutubeSites[] = {
    "youtube.com", "youtu.be", "www.youtube.com", "i.ytimg.com", "i9.ytimg.com",
    "yt3.ggpht.com", "yt4.ggpht.com", "googleapis.com", "jnn-pa.googleapis.com",
    "googleusercontent.com", "signaler-pa.youtube.com", "youtubei.googleapis.com",
    "manifest.googlevideo.com", "yt3.googleusercontent.com"
};

static const char* kGoogleVideoSites[] = {
    "rr1---sn-4axm-n8vs.googlevideo.com", "rr1---sn-gvnuxaxjvh-o8ge.googlevideo.com",
    "rr1---sn-ug5onuxaxjvh-p3ul.googlevideo.com", "rr1---sn-ug5onuxaxjvh-n8v6.googlevideo.com",
    "rr4---sn-q4flrnsl.googlevideo.com", "rr10---sn-gvnuxaxjvh-304z.googlevideo.com",
    "rr14---sn-n8v7kn7r.googlevideo.com", "rr16---sn-axq7sn76.googlevideo.com",
    "rr1---sn-8ph2xajvh-5xge.googlevideo.com", "rr1---sn-gvnuxaxjvh-5gie.googlevideo.com",
    "rr12---sn-gvnuxaxjvh-bvwz.googlevideo.com", "rr5---sn-n8v7knez.googlevideo.com",
    "rr1---sn-u5uuxaxjvhg0-ocje.googlevideo.com", "rr2---sn-q4fl6ndl.googlevideo.com",
    "rr5---sn-gvnuxaxjvh-n8vk.googlevideo.com", "rr4---sn-jvhnu5g-c35d.googlevideo.com",
    "rr1---sn-q4fl6n6y.googlevideo.com", "rr2---sn-hgn7ynek.googlevideo.com",
    "rr1---sn-xguxaxjvh-gufl.googlevideo.com"
};

// ============================================================================
// String & File Utilities
// ============================================================================
static std::wstring Utf8ToUtf16(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    if (size <= 0) return L"";
    std::wstring out(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &out[0], size);
    return out;
}

static std::string Utf16ToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    if (size <= 0) return "";
    std::string out(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &out[0], size, NULL, NULL);
    return out;
}

static std::string TrimA(const std::string& s) {
    size_t a = 0;
    while (a < s.size() && (unsigned char)s[a] <= ' ') ++a;
    size_t b = s.size();
    while (b > a && (unsigned char)s[b - 1] <= ' ') --b;
    return s.substr(a, b - a);
}

static std::string ToLowerA(std::string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

static std::string ReplaceAllA(std::string str, const std::string& from, const std::string& to) {
    size_t pos = 0;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.length(), to);
        pos += to.length();
    }
    return str;
}

static bool FileExistsW(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

static bool DirExistsW(const std::wstring& path) {
    DWORD attr = GetFileAttributesW(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
}

// ============================================================================
// Shell Argument Parser & IP/Port Detection
// ============================================================================
static std::vector<std::string> ShellSplit(const std::string& str) {
    std::vector<std::string> tokens;
    char quoteChar = ' ';
    bool escaping = false;
    bool quoting = false;
    int lastCloseQuoteIdx = -999999;
    std::string current;

    for (int i = 0; i < (int)str.size(); ++i) {
        char c = str[i];
        if (escaping) {
            current.push_back(c);
            escaping = false;
        } else if (c == '\\' && quoting) {
            if (i + 1 < (int)str.size() && str[i + 1] == quoteChar) {
                escaping = true;
            } else {
                current.push_back(c);
            }
        } else if (quoting && c == quoteChar) {
            quoting = false;
            lastCloseQuoteIdx = i;
        } else if (!quoting && (c == '\'' || c == '"')) {
            quoting = true;
            quoteChar = c;
        } else if (!quoting && isspace((unsigned char)c)) {
            if (!current.empty() || lastCloseQuoteIdx == i - 1) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(c);
        }
    }
    if (!current.empty() || lastCloseQuoteIdx == (int)str.size() - 1) {
        tokens.push_back(current);
    }

    // Strip Linux-only unsupported flags on Windows
    std::vector<std::string> filtered;
    for (const auto& t : tokens) {
        if (t != "-S" && t != "-Y") filtered.push_back(t);
    }
    return filtered;
}

static void CheckIpAndPortInCmd(const std::vector<std::string>& args, std::string& outIp, std::string& outPort) {
    auto getVal = [&](const std::vector<std::string>& keys) -> std::string {
        for (size_t i = 0; i < args.size(); ++i) {
            const std::string& arg = args[i];
            for (const auto& key : keys) {
                if (key.rfind("--", 0) == 0) {
                    if (arg == key && i + 1 < args.size()) return args[i + 1];
                    if (arg.rfind(key + "=", 0) == 0) return arg.substr(key.size() + 1);
                } else if (key.rfind("-", 0) == 0) {
                    if (arg.rfind(key, 0) == 0 && arg.size() > key.size()) return arg.substr(key.size());
                    if (arg == key && i + 1 < args.size()) return args[i + 1];
                }
            }
        }
        return "";
    };
    outIp = getVal({ "--ip", "-i" });
    outPort = getVal({ "--port", "-p" });
}

static std::wstring QuoteArgW(const std::wstring& arg) {
    if (arg.empty()) return L"\"\"";
    bool needQuote = false;
    for (wchar_t c : arg) {
        if (c == L' ' || c == L'\t' || c == L'"') { needQuote = true; break; }
    }
    if (!needQuote) return arg;
    std::wstring out = L"\"";
    for (wchar_t c : arg) {
        if (c == L'"') out += L"\\\"";
        else out += c;
    }
    out += L"\"";
    return out;
}

// ============================================================================
// SOCKS5 + Schannel TLS + HTTP Probe Engine
// ============================================================================
static SOCKET ConnectTcpWithTimeout(const std::string& ip, int port, int timeoutMs) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return INVALID_SOCKET;

    u_long nonBlock = 1;
    ioctlsocket(s, FIONBIO, &nonBlock);

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((u_short)port);
    inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

    int res = connect(s, (sockaddr*)&addr, sizeof(addr));
    if (res == SOCKET_ERROR && WSAGetLastError() != WSAEWOULDBLOCK) {
        closesocket(s);
        return INVALID_SOCKET;
    }

    fd_set writeSet, errSet;
    FD_ZERO(&writeSet);
    FD_ZERO(&errSet);
    FD_SET(s, &writeSet);
    FD_SET(s, &errSet);

    timeval tv;
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;

    res = select(0, NULL, &writeSet, &errSet, &tv);
    if (res <= 0 || FD_ISSET(s, &errSet) || !FD_ISSET(s, &writeSet)) {
        closesocket(s);
        return INVALID_SOCKET;
    }

    int soErr = 0;
    int len = sizeof(soErr);
    getsockopt(s, SOL_SOCKET, SO_ERROR, (char*)&soErr, &len);
    if (soErr != 0) {
        closesocket(s);
        return INVALID_SOCKET;
    }

    nonBlock = 0;
    ioctlsocket(s, FIONBIO, &nonBlock);
    DWORD tmo = (DWORD)timeoutMs;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tmo, sizeof(tmo));
    setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tmo, sizeof(tmo));
    return s;
}

static bool SendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

static bool RecvExact(SOCKET s, char* buf, int len) {
    int got = 0;
    while (got < len) {
        int n = recv(s, buf + got, len - got, 0);
        if (n <= 0) return false;
        got += n;
    }
    return true;
}

static SOCKET ConnectSocks5(const std::string& proxyIp, int proxyPort, const std::string& destHost, int destPort, int timeoutMs, std::string& errOut) {
    SOCKET s = ConnectTcpWithTimeout(proxyIp, proxyPort, timeoutMs);
    if (s == INVALID_SOCKET) {
        errOut = "SOCKS5 connect timeout/refused";
        return INVALID_SOCKET;
    }

    const char greet[3] = { 0x05, 0x01, 0x00 };
    if (!SendAll(s, greet, 3)) {
        closesocket(s);
        errOut = "SOCKS5 handshake send failed";
        return INVALID_SOCKET;
    }
    char gResp[2];
    if (!RecvExact(s, gResp, 2) || gResp[0] != 0x05 || gResp[1] != 0x00) {
        closesocket(s);
        errOut = "SOCKS5 negotiation failed";
        return INVALID_SOCKET;
    }

    std::vector<char> req;
    req.push_back(0x05);
    req.push_back(0x01);
    req.push_back(0x00);

    in_addr v4;
    in6_addr v6;
    if (inet_pton(AF_INET, destHost.c_str(), &v4) == 1) {
        req.push_back(0x01);
        const char* p = (const char*)&v4;
        req.insert(req.end(), p, p + 4);
    } else if (inet_pton(AF_INET6, destHost.c_str(), &v6) == 1) {
        req.push_back(0x04);
        const char* p = (const char*)&v6;
        req.insert(req.end(), p, p + 16);
    } else {
        if (destHost.size() > 255) {
            closesocket(s);
            errOut = "Hostname too long";
            return INVALID_SOCKET;
        }
        req.push_back(0x03);
        req.push_back((char)destHost.size());
        req.insert(req.end(), destHost.begin(), destHost.end());
    }
    req.push_back((char)((destPort >> 8) & 0xFF));
    req.push_back((char)(destPort & 0xFF));

    if (!SendAll(s, req.data(), (int)req.size())) {
        closesocket(s);
        errOut = "SOCKS5 request send failed";
        return INVALID_SOCKET;
    }

    char cResp[4];
    if (!RecvExact(s, cResp, 4) || cResp[0] != 0x05 || cResp[1] != 0x00) {
        closesocket(s);
        errOut = "SOCKS5 connect failed (code " + std::to_string((unsigned char)cResp[1]) + ")";
        return INVALID_SOCKET;
    }

    char addrType = cResp[3];
    if (addrType == 0x01) {
        char tmp[6]; RecvExact(s, tmp, 6);
    } else if (addrType == 0x03) {
        unsigned char alen = 0;
        if (RecvExact(s, (char*)&alen, 1)) {
            std::vector<char> tmp(alen + 2);
            RecvExact(s, tmp.data(), (int)tmp.size());
        }
    } else if (addrType == 0x04) {
        char tmp[18]; RecvExact(s, tmp, 18);
    }

    return s;
}

struct TlsSession {
    SOCKET sock = INVALID_SOCKET;
    bool useTls = false;
    CredHandle hCred = {};
    CtxtHandle hCtx = {};
    bool hasCred = false;
    bool hasCtx = false;
    SecPkgContext_StreamSizes sizes = {};
    std::vector<char> extraEncrypted;
    std::vector<char> decryptedBuf;

    ~TlsSession() {
        if (hasCtx) DeleteSecurityContext(&hCtx);
        if (hasCred) FreeCredentialsHandle(&hCred);
        if (sock != INVALID_SOCKET) closesocket(sock);
    }

    bool Handshake(const std::string& host, std::string& errOut) {
        SCHANNEL_CRED cred = {};
        cred.dwVersion = SCHANNEL_CRED_VERSION;
        cred.dwFlags = SCH_CRED_NO_DEFAULT_CREDS | SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_IGNORE_NO_REVOCATION_CHECK;
        cred.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT | SP_PROT_TLS1_3_CLIENT;

        TimeStamp ts;
        SECURITY_STATUS st = AcquireCredentialsHandleW(
            NULL, (LPWSTR)UNISP_NAME_W, SECPKG_CRED_OUTBOUND,
            NULL, &cred, NULL, NULL, &hCred, &ts
        );
        if (st != SEC_E_OK) {
            // Fallback without TLS 1.3 flag for older Windows
            cred.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT;
            st = AcquireCredentialsHandleW(NULL, (LPWSTR)UNISP_NAME_W, SECPKG_CRED_OUTBOUND, NULL, &cred, NULL, NULL, &hCred, &ts);
        }
        if (st != SEC_E_OK) {
            errOut = "AcquireCredentialsHandle failed";
            return false;
        }
        hasCred = true;

        std::wstring whost = Utf8ToUtf16(host);
        DWORD ctxFlags = ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY |
                         ISC_REQ_EXTENDED_ERROR | ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM;
        DWORD outFlags = 0;

        SecBuffer outBuf = { 0, SECBUFFER_TOKEN, NULL };
        SecBufferDesc outDesc = { SECBUFFER_VERSION, 1, &outBuf };

        st = InitializeSecurityContextW(
            &hCred, NULL, (SEC_WCHAR*)whost.c_str(), ctxFlags, 0,
            SECURITY_NATIVE_DREP, NULL, 0, &hCtx, &outDesc, &outFlags, &ts
        );
        if (st != SEC_I_CONTINUE_NEEDED && st != SEC_E_OK) {
            errOut = "TLS init failed";
            return false;
        }
        hasCtx = true;

        if (outBuf.cbBuffer > 0 && outBuf.pvBuffer) {
            bool ok = SendAll(sock, (const char*)outBuf.pvBuffer, outBuf.cbBuffer);
            FreeContextBuffer(outBuf.pvBuffer);
            if (!ok) { errOut = "TLS send ClientHello failed"; return false; }
        }

        std::vector<char> ioBuf(32768);
        int ioLen = 0;

        while (st == SEC_I_CONTINUE_NEEDED || st == SEC_E_INCOMPLETE_MESSAGE) {
            if (st == SEC_E_INCOMPLETE_MESSAGE || ioLen == 0) {
                if (ioLen >= (int)ioBuf.size()) ioBuf.resize(ioBuf.size() * 2);
                int n = recv(sock, ioBuf.data() + ioLen, (int)ioBuf.size() - ioLen, 0);
                if (n <= 0) {
                    errOut = "TLS handshake recv failed/timeout";
                    return false;
                }
                ioLen += n;
            }

            SecBuffer inBufs[2];
            inBufs[0].pvBuffer = ioBuf.data();
            inBufs[0].cbBuffer = ioLen;
            inBufs[0].BufferType = SECBUFFER_TOKEN;
            inBufs[1].pvBuffer = NULL;
            inBufs[1].cbBuffer = 0;
            inBufs[1].BufferType = SECBUFFER_EMPTY;
            SecBufferDesc inDesc = { SECBUFFER_VERSION, 2, inBufs };

            outBuf = { 0, SECBUFFER_TOKEN, NULL };
            outDesc = { SECBUFFER_VERSION, 1, &outBuf };

            st = InitializeSecurityContextW(
                &hCred, &hCtx, (SEC_WCHAR*)whost.c_str(), ctxFlags, 0,
                SECURITY_NATIVE_DREP, &inDesc, 0, NULL, &outDesc, &outFlags, &ts
            );

            if (outBuf.cbBuffer > 0 && outBuf.pvBuffer) {
                bool ok = SendAll(sock, (const char*)outBuf.pvBuffer, outBuf.cbBuffer);
                FreeContextBuffer(outBuf.pvBuffer);
                if (!ok) { errOut = "TLS handshake send failed"; return false; }
            }

            if (st == SEC_E_INCOMPLETE_MESSAGE) continue;

            if (inBufs[1].BufferType == SECBUFFER_EXTRA && inBufs[1].cbBuffer > 0) {
                int extra = (int)inBufs[1].cbBuffer;
                memmove(ioBuf.data(), ioBuf.data() + (ioLen - extra), extra);
                ioLen = extra;
            } else {
                ioLen = 0;
            }

            if (st != SEC_E_OK && st != SEC_I_CONTINUE_NEEDED) {
                errOut = "TLS handshake error";
                return false;
            }
        }

        if (ioLen > 0) {
            extraEncrypted.assign(ioBuf.data(), ioBuf.data() + ioLen);
        }

        if (QueryContextAttributesW(&hCtx, SECPKG_ATTR_STREAM_SIZES, &sizes) != SEC_E_OK) {
            errOut = "QueryContextAttributes failed";
            return false;
        }
        return true;
    }

    bool SendData(const char* data, int len) {
        if (!useTls) return SendAll(sock, data, len);
        int offset = 0;
        while (offset < len) {
            int chunk = std::min<int>(len - offset, (int)sizes.cbMaximumMessage);
            std::vector<char> msgBuf(sizes.cbHeader + chunk + sizes.cbTrailer);
            memcpy(msgBuf.data() + sizes.cbHeader, data + offset, chunk);

            SecBuffer bufs[4];
            bufs[0] = { sizes.cbHeader, SECBUFFER_STREAM_HEADER, msgBuf.data() };
            bufs[1] = { (unsigned long)chunk, SECBUFFER_DATA, msgBuf.data() + sizes.cbHeader };
            bufs[2] = { sizes.cbTrailer, SECBUFFER_STREAM_TRAILER, msgBuf.data() + sizes.cbHeader + chunk };
            bufs[3] = { 0, SECBUFFER_EMPTY, NULL };
            SecBufferDesc desc = { SECBUFFER_VERSION, 4, bufs };

            if (EncryptMessage(&hCtx, 0, &desc, 0) != SEC_E_OK) return false;
            int total = (int)(bufs[0].cbBuffer + bufs[1].cbBuffer + bufs[2].cbBuffer);
            if (!SendAll(sock, msgBuf.data(), total)) return false;
            offset += chunk;
        }
        return true;
    }

    int RecvData(char* out, int maxLen) {
        if (!useTls) return recv(sock, out, maxLen, 0);

        if (!decryptedBuf.empty()) {
            int take = std::min<int>(maxLen, (int)decryptedBuf.size());
            memcpy(out, decryptedBuf.data(), take);
            decryptedBuf.erase(decryptedBuf.begin(), decryptedBuf.begin() + take);
            return take;
        }

        while (true) {
            if (!extraEncrypted.empty()) {
                SecBuffer bufs[4];
                bufs[0] = { (unsigned long)extraEncrypted.size(), SECBUFFER_DATA, extraEncrypted.data() };
                bufs[1] = { 0, SECBUFFER_EMPTY, NULL };
                bufs[2] = { 0, SECBUFFER_EMPTY, NULL };
                bufs[3] = { 0, SECBUFFER_EMPTY, NULL };
                SecBufferDesc desc = { SECBUFFER_VERSION, 4, bufs };

                SECURITY_STATUS st = DecryptMessage(&hCtx, &desc, 0, NULL);
                if (st == SEC_E_OK || st == SEC_I_RENEGOTIATE) {
                    std::vector<char> leftover;
                    for (int i = 0; i < 4; ++i) {
                        if (bufs[i].BufferType == SECBUFFER_DATA && bufs[i].cbBuffer > 0) {
                            const char* p = (const char*)bufs[i].pvBuffer;
                            decryptedBuf.insert(decryptedBuf.end(), p, p + bufs[i].cbBuffer);
                        } else if (bufs[i].BufferType == SECBUFFER_EXTRA && bufs[i].cbBuffer > 0) {
                            const char* p = (const char*)bufs[i].pvBuffer;
                            leftover.assign(p, p + bufs[i].cbBuffer);
                        }
                    }
                    extraEncrypted = std::move(leftover);
                    if (!decryptedBuf.empty()) {
                        int take = std::min<int>(maxLen, (int)decryptedBuf.size());
                        memcpy(out, decryptedBuf.data(), take);
                        decryptedBuf.erase(decryptedBuf.begin(), decryptedBuf.begin() + take);
                        return take;
                    }
                    if (st == SEC_I_RENEGOTIATE) continue;
                } else if (st == SEC_I_CONTEXT_EXPIRED) {
                    return 0;
                } else if (st != SEC_E_INCOMPLETE_MESSAGE) {
                    return -1;
                }
            }

            char tmp[16384];
            int n = recv(sock, tmp, sizeof(tmp), 0);
            if (n <= 0) return n;
            extraEncrypted.insert(extraEncrypted.end(), tmp, tmp + n);
        }
    }
};

struct ParsedUrl {
    std::string scheme;
    std::string host;
    int port = 443;
    std::string path = "/";
};

static bool ParseUrl(const std::string& url, ParsedUrl& out) {
    size_t pos = url.find("://");
    if (pos == std::string::npos) return false;
    out.scheme = ToLowerA(url.substr(0, pos));
    size_t hostStart = pos + 3;
    size_t pathStart = url.find('/', hostStart);
    std::string hostPort = (pathStart == std::string::npos) ? url.substr(hostStart) : url.substr(hostStart, pathStart - hostStart);
    out.path = (pathStart == std::string::npos) ? "/" : url.substr(pathStart);

    size_t colon = hostPort.rfind(':');
    if (colon != std::string::npos && hostPort.find(']') == std::string::npos) {
        out.host = hostPort.substr(0, colon);
        out.port = atoi(hostPort.substr(colon + 1).c_str());
    } else {
        out.host = hostPort;
        out.port = (out.scheme == "http") ? 80 : 443;
    }
    return !out.host.empty();
}

static std::pair<bool, std::string> CheckUrl(const std::string& proxyIp, int proxyPort, const std::string& urlStr, double timeoutSec) {
    std::string currentUrl = urlStr;
    int timeoutMs = (int)(timeoutSec * 1000.0);
    if (timeoutMs < 500) timeoutMs = 500;

    for (int redir = 0; redir < 5; ++redir) {
        ParsedUrl u;
        if (!ParseUrl(currentUrl, u)) return { false, "Invalid URL" };
        if (u.scheme != "https" && u.scheme != "http") return { false, "Unsupported scheme " + u.scheme };

        std::string err;
        SOCKET s = ConnectSocks5(proxyIp, proxyPort, u.host, u.port, timeoutMs, err);
        if (s == INVALID_SOCKET) return { false, err };

        TlsSession sess;
        sess.sock = s;
        sess.useTls = (u.scheme == "https");
        if (sess.useTls) {
            if (!sess.Handshake(u.host, err)) return { false, err };
        }

        std::string req = "GET " + u.path + " HTTP/1.1\r\n"
                          "Host: " + u.host + "\r\n"
                          "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/126.0.0.0 Safari/537.36\r\n"
                          "Accept: */*\r\n"
                          "Connection: close\r\n\r\n";

        if (!sess.SendData(req.data(), (int)req.size())) {
            return { false, "HTTP send failed" };
        }

        std::string rawResp;
        char buf[8192];
        size_t hdrEnd = std::string::npos;
        while (true) {
            int n = sess.RecvData(buf, sizeof(buf));
            if (n <= 0) break;
            rawResp.append(buf, n);
            hdrEnd = rawResp.find("\r\n\r\n");
            if (hdrEnd != std::string::npos) break;
            if (rawResp.size() > 65536) break;
        }

        if (hdrEnd == std::string::npos) {
            return { false, "No HTTP response" };
        }

        std::string headers = rawResp.substr(0, hdrEnd);
        std::string bodyInit = rawResp.substr(hdrEnd + 4);

        int statusCode = 0;
        size_t firstLineEnd = headers.find("\r\n");
        std::string statusLine = (firstLineEnd == std::string::npos) ? headers : headers.substr(0, firstLineEnd);
        size_t sp = statusLine.find(' ');
        if (sp != std::string::npos) {
            statusCode = atoi(statusLine.c_str() + sp + 1);
        }

        long long declaredLen = -1;
        std::string location;
        std::istringstream hss(headers);
        std::string hline;
        std::getline(hss, hline); // skip status line
        while (std::getline(hss, hline)) {
            if (!hline.empty() && hline.back() == '\r') hline.pop_back();
            size_t col = hline.find(':');
            if (col != std::string::npos) {
                std::string k = ToLowerA(TrimA(hline.substr(0, col)));
                std::string v = TrimA(hline.substr(col + 1));
                if (k == "content-length") declaredLen = atoll(v.c_str());
                else if (k == "location") location = v;
            }
        }

        if ((statusCode == 301 || statusCode == 302 || statusCode == 303 || statusCode == 307 || statusCode == 308) && !location.empty()) {
            if (location.find("://") != std::string::npos) {
                currentUrl = location;
            } else if (!location.empty() && location[0] == '/') {
                currentUrl = u.scheme + "://" + u.host + location;
            } else {
                currentUrl = u.scheme + "://" + u.host + "/" + location;
            }
            continue;
        }

        long long actualLen = (long long)bodyInit.size();
        long long limit = (declaredLen > 0) ? declaredLen : (1024LL * 1024LL);
        while (actualLen < limit) {
            int n = sess.RecvData(buf, sizeof(buf));
            if (n <= 0) break;
            actualLen += n;
        }

        if (declaredLen <= 0 || actualLen >= declaredLen) {
            return { true, "Success (" + std::to_string(statusCode) + ")" };
        } else {
            return { false, "Block detected (read " + std::to_string(actualLen) + " bytes, declared " + std::to_string(declaredLen) + ")" };
        }
    }
    return { false, "Too many redirects" };
}

// ============================================================================
// Subprocess & Port Management
// ============================================================================
struct SubProc {
    HANDLE hProcess = NULL;
    HANDLE hThread = NULL;
    HANDLE hStdErrRead = NULL;
};

static bool StartByeDPI(const std::wstring& exePath, const std::vector<std::string>& args, SubProc& outProc) {
    std::wstring cmdLine = QuoteArgW(exePath);
    for (const auto& a : args) {
        cmdLine += L" " + QuoteArgW(Utf8ToUtf16(a));
    }

    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE hRead = NULL, hWrite = NULL;
    CreatePipe(&hRead, &hWrite, &sa, 0);
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;
    si.hStdInput = NULL;

    PROCESS_INFORMATION pi = {};
    std::vector<wchar_t> cmdBuf(cmdLine.begin(), cmdLine.end());
    cmdBuf.push_back(L'\0');

    BOOL ok = CreateProcessW(
        NULL, cmdBuf.data(), NULL, NULL, TRUE,
        CREATE_NO_WINDOW, NULL, NULL, &si, &pi
    );
    CloseHandle(hWrite);

    if (!ok) {
        CloseHandle(hRead);
        return false;
    }
    outProc.hProcess = pi.hProcess;
    outProc.hThread = pi.hThread;
    outProc.hStdErrRead = hRead;
    return true;
}

static void StopByeDPI(SubProc& proc) {
    if (proc.hProcess) {
        TerminateProcess(proc.hProcess, 0);
        WaitForSingleObject(proc.hProcess, 1500);
        CloseHandle(proc.hProcess);
        proc.hProcess = NULL;
    }
    if (proc.hThread) {
        CloseHandle(proc.hThread);
        proc.hThread = NULL;
    }
    if (proc.hStdErrRead) {
        CloseHandle(proc.hStdErrRead);
        proc.hStdErrRead = NULL;
    }
}

static bool WaitForProxyPort(SubProc& proc, const std::string& ip, int port, double timeoutSec, std::string& errOut) {
    ULONGLONG start = GetTickCount64();
    ULONGLONG limitMs = (ULONGLONG)(timeoutSec * 1000.0);

    while (GetTickCount64() - start < limitMs) {
        if (WaitForSingleObject(proc.hProcess, 0) == WAIT_OBJECT_0) {
            DWORD code = 0;
            GetExitCodeProcess(proc.hProcess, &code);
            std::string errText;
            if (proc.hStdErrRead) {
                DWORD avail = 0;
                if (PeekNamedPipe(proc.hStdErrRead, NULL, 0, NULL, &avail, NULL) && avail > 0) {
                    std::string buf(std::min<DWORD>(avail, 1024), '\0');
                    DWORD read = 0;
                    if (ReadFile(proc.hStdErrRead, &buf[0], (DWORD)buf.size(), &read, NULL)) {
                        buf.resize(read);
                        errText = TrimA(buf);
                    }
                }
            }
            errOut = "Ошибка ciadpi (код " + std::to_string(code) + "): " + (errText.empty() ? "процесс завершился" : errText);
            return false;
        }
        SOCKET s = ConnectTcpWithTimeout(ip, port, 250);
        if (s != INVALID_SOCKET) {
            closesocket(s);
            return true;
        }
        Sleep(80);
    }
    errOut = "Порт " + ip + ":" + std::to_string(port) + " не открылся (таймаут)";
    return false;
}

static void WaitForPortClosed(const std::string& ip, int port, double timeoutSec) {
    ULONGLONG start = GetTickCount64();
    ULONGLONG limitMs = (ULONGLONG)(timeoutSec * 1000.0);
    while (GetTickCount64() - start < limitMs) {
        SOCKET s = ConnectTcpWithTimeout(ip, port, 150);
        if (s == INVALID_SOCKET) return;
        closesocket(s);
        Sleep(80);
    }
}

static void EnsurePortAvailable(const std::string& ip, int port) {
    SOCKET s = ConnectTcpWithTimeout(ip, port, 200);
    if (s != INVALID_SOCKET) {
        closesocket(s);
        const wchar_t* cmds[] = { L"taskkill /F /IM zdpi.exe", L"taskkill /F /IM ciadpi.exe" };
        for (const wchar_t* c : cmds) {
            STARTUPINFOW si = { sizeof(si) };
            si.dwFlags = STARTF_USESHOWWINDOW;
            si.wShowWindow = SW_HIDE;
            PROCESS_INFORMATION pi = {};
            std::wstring buf(c);
            if (CreateProcessW(NULL, &buf[0], NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
                WaitForSingleObject(pi.hProcess, 2000);
                CloseHandle(pi.hProcess);
                CloseHandle(pi.hThread);
            }
        }
        Sleep(300);
    }
}

static std::string RunHiddenCapture(const std::wstring& exePath, const std::wstring& args, DWORD timeoutMs, DWORD* exitCodeOut = NULL) {
    std::wstring cmdLine = QuoteArgW(exePath);
    if (!args.empty()) cmdLine += L" " + args;

    SECURITY_ATTRIBUTES sa = { sizeof(sa), NULL, TRUE };
    HANDLE hRead = NULL, hWrite = NULL;
    CreatePipe(&hRead, &hWrite, &sa, 0);
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si = { sizeof(si) };
    si.dwFlags = STARTF_USESHOWWINDOW | STARTF_USESTDHANDLES;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = hWrite;
    si.hStdError = hWrite;

    PROCESS_INFORMATION pi = {};
    std::vector<wchar_t> buf(cmdLine.begin(), cmdLine.end());
    buf.push_back(L'\0');

    if (!CreateProcessW(NULL, buf.data(), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(hRead);
        CloseHandle(hWrite);
        return "";
    }
    CloseHandle(hWrite);

    std::string out;
    ULONGLONG start = GetTickCount64();
    char tmp[4096];
    while (true) {
        DWORD avail = 0;
        while (PeekNamedPipe(hRead, NULL, 0, NULL, &avail, NULL) && avail > 0) {
            DWORD read = 0;
            if (ReadFile(hRead, tmp, sizeof(tmp), &read, NULL) && read > 0) {
                out.append(tmp, read);
            } else break;
        }
        if (WaitForSingleObject(pi.hProcess, 50) == WAIT_OBJECT_0) {
            while (PeekNamedPipe(hRead, NULL, 0, NULL, &avail, NULL) && avail > 0) {
                DWORD read = 0;
                if (ReadFile(hRead, tmp, sizeof(tmp), &read, NULL) && read > 0) out.append(tmp, read);
                else break;
            }
            break;
        }
        if (GetTickCount64() - start > timeoutMs) {
            TerminateProcess(pi.hProcess, 1);
            break;
        }
    }

    if (exitCodeOut) GetExitCodeProcess(pi.hProcess, exitCodeOut);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(hRead);
    return out;
}

// ============================================================================
// Data Models & Global State
// ============================================================================
struct StrategyResult {
    std::string strategy;
    double overallPct = 0.0;
    double priorityPct = 0.0;
    int successCount = 0;
    int totalCount = 0;
    int priSucc = 0;
    int priTot = 0;
    bool pipOk = false;
    std::string pipMsg = "Не проверялось";
    std::map<std::string, std::pair<bool, std::string>> details;
};

struct AIStrategyItem {
    double predictedScore = 0.0;
    std::string strategy;
    std::string reason;
};

static std::wstring g_rootDir;
static std::wstring g_sitesFile;
static std::wstring g_strategiesFile;
static std::wstring g_priorityFile;
static std::wstring g_mlExePath;
static std::wstring g_mlHistoryFile;

static std::vector<std::string> g_domains;
static std::vector<std::string> g_prioritySites;
static std::vector<std::string> g_strategies;
static std::vector<StrategyResult> g_results;
static std::vector<AIStrategyItem> g_aiStrategies;

static std::atomic<bool> g_isTesting(false);
static std::atomic<bool> g_cancelRequested(false);
static std::mutex g_dataMutex;

static int g_sortCol = -1;
static bool g_sortDesc = true;

// GUI Handles
static HWND g_hMainWnd = NULL;
static HWND g_hEditPath, g_hBtnBrowse, g_hEditSni, g_hEditPort, g_hEditConc, g_hEditTimeout, g_hEditDelay;
static HWND g_hLvDomains, g_hEditNewDom, g_hBtnAddDom, g_hBtnRemDom, g_hBtnResetDom, g_hBtnAddYt, g_hBtnOnlyYt;
static HWND g_hBtnStart, g_hBtnStop, g_hProgress, g_hLblStatus, g_hTabs;
static HWND g_hLvResults, g_hLvDetails, g_hBtnApply, g_hBtnCopy, g_hBtnAiQuick;
static HWND g_hHdrResults = NULL, g_hHdrAi = NULL;
static HWND g_hLblMlStatus, g_hLblMlFactors, g_hBtnMlTrain, g_hBtnMlGen, g_hLvAi, g_hBtnAiAddQ, g_hBtnAiApply;
static std::vector<HWND> g_tab0Controls;
static std::vector<HWND> g_tab1Controls;
static std::vector<HWND> g_groupBoxes;

static HFONT g_hFontTitle = NULL;
static HFONT g_hFontNormal = NULL;
static HFONT g_hFontBold = NULL;
static HFONT g_hFontItalic = NULL;
static HBRUSH g_hBrushBg = NULL;      // #1a1a1a
static HBRUSH g_hBrushCard = NULL;    // #222222
static HBRUSH g_hBrushEdit = NULL;    // #2a2a2a
static HWND g_hoveredBtn = NULL;

static COLORREF g_colBg = RGB(26, 26, 26);
static COLORREF g_colCard = RGB(34, 34, 34);
static COLORREF g_colEdit = RGB(42, 42, 42);
static COLORREF g_colText = RGB(208, 208, 208);

// ============================================================================
// Path Resolution & File I/O
// ============================================================================
static std::wstring FindZdpiExecutable() {
    std::vector<std::wstring> cands = {
        g_rootDir + L"\\zdpi.exe",
        g_rootDir + L"\\ciadpi.exe",
        g_rootDir + L"\\byedpi\\zdpi.exe",
        g_rootDir + L"\\byedpi\\ciadpi.exe",
        L"C:\\Program Files\\zdpi\\zdpi.exe",
        L"C:\\Program Files\\byedpi\\ciadpi.exe"
    };
    for (const auto& c : cands) {
        if (FileExistsW(c)) return c;
    }
    return g_rootDir + L"\\byedpi\\zdpi.exe";
}

static void InitPaths() {
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::wstring dir = exePath;
    size_t pos = dir.find_last_of(L"\\/");
    if (pos != std::wstring::npos) dir = dir.substr(0, pos);

    std::wstring cand2 = dir + L"\\..";
    if (DirExistsW(cand2 + L"\\byedpi") || FileExistsW(cand2 + L"\\config.json") || FileExistsW(cand2 + L"\\data\\config.json")) {
        wchar_t full[MAX_PATH];
        GetFullPathNameW(cand2.c_str(), MAX_PATH, full, NULL);
        g_rootDir = full;
    } else {
        g_rootDir = dir;
    }

    auto resolveTxt = [&](const wchar_t* name) -> std::wstring {
        std::wstring p1 = g_rootDir + L"\\" + name;
        if (FileExistsW(p1)) return p1;
        std::wstring p2 = g_rootDir + L"\\byedpi\\" + name;
        if (FileExistsW(p2)) return p2;
        return DirExistsW(g_rootDir + L"\\byedpi") ? p2 : p1;
    };

    g_sitesFile = resolveTxt(L"byedpi_tester_sites.txt");
    g_strategiesFile = resolveTxt(L"byedpi_tester_strategies.txt");
    g_priorityFile = resolveTxt(L"byedpi_tester_priority_sites.txt");

    std::wstring ml1 = g_rootDir + L"\\bin\\zdpi_ml_optimizer.exe";
    std::wstring ml2 = dir + L"\\zdpi_ml_optimizer.exe";
    if (FileExistsW(ml1)) g_mlExePath = ml1;
    else if (FileExistsW(ml2)) g_mlExePath = ml2;

    std::wstring hist1 = g_rootDir + L"\\ui\\zdpi_ml_history.json";
    std::wstring hist2 = g_rootDir + L"\\data\\zdpi_ml_history.json";
    if (FileExistsW(hist1)) g_mlHistoryFile = hist1;
    else if (FileExistsW(hist2)) g_mlHistoryFile = hist2;
    else g_mlHistoryFile = hist1;
}

static std::vector<std::string> ReadLinesFile(const std::wstring& path) {
    std::vector<std::string> out;
    std::ifstream ifs(path.c_str());
    if (!ifs.is_open()) return out;
    std::string line;
    while (std::getline(ifs, line)) {
        std::string t = TrimA(line);
        if (!t.empty() && t[0] != '#') out.push_back(t);
    }
    return out;
}

static void SaveLinesFile(const std::wstring& path, const std::string& header, const std::vector<std::string>& lines) {
    std::ofstream ofs(path.c_str(), std::ios::binary);
    if (!ofs.is_open()) return;
    ofs << header << "\n\n";
    for (const auto& l : lines) ofs << l << "\n";
}

static void LoadAllLists() {
    g_domains = ReadLinesFile(g_sitesFile);
    if (g_domains.empty()) {
        for (const char* s : kGeneralSites) g_domains.push_back(s);
        for (const char* s : kYoutubeSites) g_domains.push_back(s);
        for (const char* s : kGoogleVideoSites) g_domains.push_back(s);
        SaveLinesFile(g_sitesFile, "# Список сайтов/доменов для проверки ByeDPI стратегий", g_domains);
    }

    auto rawStrats = ReadLinesFile(g_strategiesFile);
    g_strategies.clear();
    for (const auto& s : rawStrats) {
        auto toks = ShellSplit(s);
        std::string joined;
        for (size_t i = 0; i < toks.size(); ++i) {
            if (i > 0) joined += " ";
            joined += toks[i];
        }
        if (!joined.empty()) g_strategies.push_back(joined);
    }
    if (g_strategies.empty()) {
        for (const char* s : kDefaultStrategies) g_strategies.push_back(s);
        SaveLinesFile(g_strategiesFile, "# Список стратегий ByeDPI для тестирования", g_strategies);
    }

    g_prioritySites = ReadLinesFile(g_priorityFile);
    if (g_prioritySites.empty()) {
        for (const auto& d : g_domains) {
            if (d.find("youtube") != std::string::npos || d.find("googlevideo") != std::string::npos || d.find("rutracker") != std::string::npos) {
                g_prioritySites.push_back(d);
            }
        }
        if (g_prioritySites.empty()) g_prioritySites = g_domains;
        SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
    }
}

static bool IsPrioritySite(const std::string& dom) {
    return std::find(g_prioritySites.begin(), g_prioritySites.end(), dom) != g_prioritySites.end();
}

// ============================================================================
// Config.json & Clipboard Integration
// ============================================================================
static void CopyToClipboardW(const std::wstring& text) {
    if (!OpenClipboard(g_hMainWnd)) return;
    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hMem) {
        void* p = GlobalLock(hMem);
        memcpy(p, text.c_str(), bytes);
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    }
    CloseClipboard();
}

static std::string EscapeJsonString(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '"') out += "\\\"";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

static bool SaveStrategyToConfigJson(const std::string& finalParams) {
    std::vector<std::wstring> cands = {
        g_rootDir + L"\\data\\config.json",
        g_rootDir + L"\\config.json"
    };
    std::wstring target;
    for (const auto& c : cands) {
        if (FileExistsW(c)) { target = c; break; }
    }
    if (target.empty()) return false;

    std::ifstream ifs(target.c_str(), std::ios::binary);
    if (!ifs.is_open()) return false;
    std::ostringstream ss;
    ss << ifs.rdbuf();
    std::string content = ss.str();
    ifs.close();

    auto setJsonField = [&](const std::string& key, const std::string& rawValue) {
        std::string searchKey = "\"" + key + "\"";
        size_t pos = content.find(searchKey);
        if (pos != std::string::npos) {
            size_t colon = content.find(':', pos + searchKey.size());
            if (colon != std::string::npos) {
                size_t valStart = colon + 1;
                while (valStart < content.size() && isspace((unsigned char)content[valStart])) ++valStart;
                size_t valEnd = valStart;
                if (valStart < content.size() && content[valStart] == '"') {
                    ++valEnd;
                    while (valEnd < content.size()) {
                        if (content[valEnd] == '\\') valEnd += 2;
                        else if (content[valEnd] == '"') { ++valEnd; break; }
                        else ++valEnd;
                    }
                } else {
                    while (valEnd < content.size() && content[valEnd] != ',' && content[valEnd] != '}' && content[valEnd] != '\n' && content[valEnd] != '\r') {
                        ++valEnd;
                    }
                }
                content.replace(valStart, valEnd - valStart, rawValue);
                return;
            }
        }
        size_t closeBrace = content.rfind('}');
        if (closeBrace != std::string::npos) {
            std::string ins = ",\n  " + searchKey + ": " + rawValue + "\n";
            content.insert(closeBrace, ins);
        }
    };

    setJsonField("use_custom_settings", "true");
    setJsonField("byedpi_params", "\"" + EscapeJsonString(finalParams) + "\"");

    std::ofstream ofs(target.c_str(), std::ios::binary);
    if (!ofs.is_open()) return false;
    ofs << content;
    return true;
}

// ============================================================================
// ML Optimizer Bridge
// ============================================================================
static int CountMlHistoryEntries() {
    if (g_mlHistoryFile.empty() || !FileExistsW(g_mlHistoryFile)) return 0;
    std::ifstream ifs(g_mlHistoryFile.c_str(), std::ios::binary);
    if (!ifs.is_open()) return 0;
    std::ostringstream ss;
    ss << ifs.rdbuf();
    std::string s = ss.str();
    int cnt = 0;
    size_t pos = 0;
    while ((pos = s.find("\"strategy\"", pos)) != std::string::npos) {
        ++cnt;
        pos += 10;
    }
    return cnt;
}

static std::vector<AIStrategyItem> ParseAiJsonArray(const std::string& json) {
    std::vector<AIStrategyItem> out;
    size_t pos = 0;
    while ((pos = json.find('{', pos)) != std::string::npos) {
        size_t end = json.find('}', pos);
        if (end == std::string::npos) break;
        std::string obj = json.substr(pos, end - pos + 1);
        pos = end + 1;

        auto extractStr = [&](const std::string& key) -> std::string {
            size_t k = obj.find("\"" + key + "\"");
            if (k == std::string::npos) return "";
            size_t c = obj.find(':', k);
            if (c == std::string::npos) return "";
            size_t q1 = obj.find('"', c + 1);
            if (q1 == std::string::npos) return "";
            std::string val;
            for (size_t i = q1 + 1; i < obj.size(); ++i) {
                if (obj[i] == '\\' && i + 1 < obj.size()) {
                    val.push_back(obj[i + 1]);
                    ++i;
                } else if (obj[i] == '"') {
                    break;
                } else {
                    val.push_back(obj[i]);
                }
            }
            return val;
        };

        auto extractNum = [&](const std::string& key) -> double {
            size_t k = obj.find("\"" + key + "\"");
            if (k == std::string::npos) return 0.0;
            size_t c = obj.find(':', k);
            if (c == std::string::npos) return 0.0;
            return atof(obj.c_str() + c + 1);
        };

        AIStrategyItem item;
        item.strategy = extractStr("strategy");
        item.reason = extractStr("reason");
        item.predictedScore = extractNum("predicted_score");
        if (!item.strategy.empty()) out.push_back(item);
    }
    return out;
}

static void UpdateMlTabState() {
    if (g_mlExePath.empty() || !FileExistsW(g_mlExePath)) {
        SetWindowTextW(g_hLblMlStatus, L"Модуль машинного обучения (zdpi_ml_optimizer.exe) не найден.");
        return;
    }
    int cnt = CountMlHistoryEntries();
    if (cnt == 0) {
        SetWindowTextW(g_hLblMlStatus, L"В истории ML пока нет данных. Запустите тестирование, чтобы обучить модель.");
        SetWindowTextW(g_hLblMlFactors, L"ИИ автоматически проанализирует зависимости после завершения тестов.");
        return;
    }
    std::wstring statusTxt = L"Обучено на " + std::to_wstring(cnt) + L" стратегиях в базе опыта. ИИ готов к генерации.";
    SetWindowTextW(g_hLblMlStatus, statusTxt.c_str());

    DWORD code = 1;
    std::string out = RunHiddenCapture(g_mlExePath, L"top-features", 5000, &code);
    if (code == 0 && !out.empty()) {
        std::istringstream iss(out);
        std::string line;
        std::wstring factors = L"Ключевые факторы успеха по оценке ИИ: ";
        bool first = true;
        while (std::getline(iss, line)) {
            size_t tab = line.find('\t');
            if (tab != std::string::npos) {
                std::string fname = TrimA(line.substr(0, tab));
                double imp = atof(line.substr(tab + 1).c_str());
                if (!first) factors += L", ";
                first = false;
                wchar_t pctBuf[32];
                swprintf_s(pctBuf, L"%.1f%%", imp * 100.0);
                factors += Utf8ToUtf16(fname) + L" (" + pctBuf + L")";
            }
        }
        if (!first) SetWindowTextW(g_hLblMlFactors, factors.c_str());
    }
}

// ============================================================================
// UI Helpers
// ============================================================================
static void RefreshDomainsListView() {
    ListView_DeleteAllItems(g_hLvDomains);
    for (size_t i = 0; i < g_domains.size(); ++i) {
        std::wstring wdom = Utf8ToUtf16(g_domains[i]);
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = (int)i;
        lvi.pszText = (LPWSTR)wdom.c_str();
        ListView_InsertItem(g_hLvDomains, &lvi);
        ListView_SetCheckState(g_hLvDomains, (int)i, IsPrioritySite(g_domains[i]) ? TRUE : FALSE);
    }
}

static void RecalculatePriorityInResults() {
    for (size_t r = 0; r < g_results.size(); ++r) {
        auto& res = g_results[r];
        int pSucc = 0, pTot = 0;
        for (const auto& ps : g_prioritySites) {
            if (std::find(g_domains.begin(), g_domains.end(), ps) != g_domains.end()) {
                ++pTot;
                auto it = res.details.find(ps);
                if (it != res.details.end() && it->second.first) ++pSucc;
            }
        }
        res.priSucc = pSucc;
        res.priTot = pTot;
        res.priorityPct = (pTot > 0) ? ((double)pSucc / pTot) * 100.0 : 0.0;

        wchar_t priBuf[64];
        if (pTot > 0) swprintf_s(priBuf, L"%.1f%% (%d/%d)", res.priorityPct, pSucc, pTot);
        else wcscpy_s(priBuf, L"-");
        ListView_SetItemText(g_hLvResults, (int)r, 2, priBuf);
    }
}

static void InsertResultRow(int rowIdx, const StrategyResult& r) {
    wchar_t buf[128];
    swprintf_s(buf, L"%d", rowIdx + 1);
    LVITEMW lvi = {};
    lvi.mask = LVIF_TEXT;
    lvi.iItem = rowIdx;
    lvi.pszText = buf;
    ListView_InsertItem(g_hLvResults, &lvi);

    swprintf_s(buf, L"%.1f%%", r.overallPct);
    ListView_SetItemText(g_hLvResults, rowIdx, 1, buf);

    if (r.priTot > 0) swprintf_s(buf, L"%.1f%% (%d/%d)", r.priorityPct, r.priSucc, r.priTot);
    else wcscpy_s(buf, L"-");
    ListView_SetItemText(g_hLvResults, rowIdx, 2, buf);

    swprintf_s(buf, L"%d / %d", r.successCount, r.totalCount);
    ListView_SetItemText(g_hLvResults, rowIdx, 3, buf);

    std::wstring pipTxt = r.pipOk ? L"OK" : L"-";
    ListView_SetItemText(g_hLvResults, rowIdx, 4, (LPWSTR)pipTxt.c_str());

    std::wstring wstrat = Utf8ToUtf16(r.strategy);
    ListView_SetItemText(g_hLvResults, rowIdx, 5, (LPWSTR)wstrat.c_str());
}

static void RefreshResultsListView() {
    ListView_DeleteAllItems(g_hLvResults);
    for (size_t i = 0; i < g_results.size(); ++i) {
        InsertResultRow((int)i, g_results[i]);
    }
}

static void ShowDetailsForRow(int row) {
    ListView_DeleteAllItems(g_hLvDetails);
    if (row < 0 || row >= (int)g_results.size()) {
        EnableWindow(g_hBtnApply, FALSE);
        EnableWindow(g_hBtnCopy, FALSE);
        return;
    }
    const auto& r = g_results[row];
    int idx = 0;
    for (const auto& kv : r.details) {
        std::wstring line = std::wstring(kv.second.first ? L"[OK]  " : L"[ERR] ") +
                            Utf8ToUtf16(kv.first) + L"   :   " + Utf8ToUtf16(kv.second.second);
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT | LVIF_PARAM;
        lvi.iItem = idx++;
        lvi.lParam = kv.second.first ? 1 : 0;
        lvi.pszText = (LPWSTR)line.c_str();
        ListView_InsertItem(g_hLvDetails, &lvi);
    }
    EnableWindow(g_hBtnApply, TRUE);
    EnableWindow(g_hBtnCopy, TRUE);
}

static std::string GetEditTextA(HWND hEdit) {
    int len = GetWindowTextLengthW(hEdit);
    std::wstring w(len + 1, L'\0');
    GetWindowTextW(hEdit, &w[0], len + 1);
    w.resize(len);
    return TrimA(Utf16ToUtf8(w));
}

// ============================================================================
// Worker Thread
// ============================================================================
struct TestOptions {
    std::wstring byedpiPath;
    std::string sni;
    std::string ip = "127.0.0.1";
    int port = 1080;
    int concurrency = 10;
    double timeout = 4.0;
    double delay = 0.2;
    std::vector<std::string> strategies;
    std::vector<std::string> sites;
    std::vector<std::string> prioritySites;
};

static void RunTestingWorker(TestOptions opts) {
    int totalStrats = (int)opts.strategies.size();
    for (int idx = 0; idx < totalStrats; ++idx) {
        if (g_cancelRequested.load()) break;

        const std::string& tmpl = opts.strategies[idx];
        std::string stratCmd = ReplaceAllA(tmpl, "{sni}", "\"" + opts.sni + "\"");

        // Notify progress
        auto* progMsg = new std::pair<int, std::wstring>(idx + 1, Utf8ToUtf16(stratCmd));
        PostMessageW(g_hMainWnd, WM_TEST_PROGRESS, (WPARAM)totalStrats, (LPARAM)progMsg);

        std::vector<std::string> parsedArgs = ShellSplit(stratCmd);
        std::string cmdIp, cmdPort;
        CheckIpAndPortInCmd(parsedArgs, cmdIp, cmdPort);

        std::string pIp = cmdIp.empty() ? opts.ip : cmdIp;
        int pPort = cmdPort.empty() ? opts.port : atoi(cmdPort.c_str());

        std::vector<std::string> finalArgs;
        if (cmdIp.empty()) { finalArgs.push_back("--ip"); finalArgs.push_back(pIp); }
        if (cmdPort.empty()) { finalArgs.push_back("--port"); finalArgs.push_back(std::to_string(pPort)); }
        finalArgs.insert(finalArgs.end(), parsedArgs.begin(), parsedArgs.end());

        EnsurePortAvailable(pIp, pPort);

        auto* res = new StrategyResult();
        res->strategy = tmpl;
        res->totalCount = (int)opts.sites.size();

        SubProc proc;
        if (!StartByeDPI(opts.byedpiPath, finalArgs, proc)) {
            for (const auto& s : opts.sites) res->details[s] = { false, "Ошибка запуска zdpi.exe" };
            PostMessageW(g_hMainWnd, WM_TEST_STRAT_DONE, 0, (LPARAM)res);
            continue;
        }

        std::string portErr;
        if (!WaitForProxyPort(proc, pIp, pPort, 4.0, portErr)) {
            StopByeDPI(proc);
            WaitForPortClosed(pIp, pPort, 1.5);
            for (const auto& s : opts.sites) res->details[s] = { false, portErr };
            PostMessageW(g_hMainWnd, WM_TEST_STRAT_DONE, 0, (LPARAM)res);
            continue;
        }

        if (g_cancelRequested.load()) {
            StopByeDPI(proc);
            delete res;
            break;
        }

        if (opts.delay > 0.0) Sleep((DWORD)(opts.delay * 1000.0));

        // Parallel site probing
        std::atomic<size_t> nextSite(0);
        std::mutex detMtx;
        int numWorkers = std::min<int>(opts.concurrency, std::max<int>(1, (int)opts.sites.size()));
        std::vector<std::thread> workers;
        for (int w = 0; w < numWorkers; ++w) {
            workers.emplace_back([&]() {
                while (!g_cancelRequested.load()) {
                    size_t si = nextSite.fetch_add(1);
                    if (si >= opts.sites.size()) break;
                    const std::string& site = opts.sites[si];
                    auto pr = CheckUrl(pIp, pPort, "https://" + site, opts.timeout);
                    std::lock_guard<std::mutex> lk(detMtx);
                    res->details[site] = pr;
                    if (pr.first) res->successCount++;
                }
            });
        }
        for (auto& th : workers) th.join();

        StopByeDPI(proc);
        WaitForPortClosed(pIp, pPort, 2.5);
        Sleep(100);

        if (g_cancelRequested.load()) {
            delete res;
            break;
        }

        res->overallPct = res->totalCount > 0 ? ((double)res->successCount / res->totalCount) * 100.0 : 0.0;
        for (const auto& ps : opts.prioritySites) {
            if (std::find(opts.sites.begin(), opts.sites.end(), ps) != opts.sites.end()) {
                res->priTot++;
                auto it = res->details.find(ps);
                if (it != res->details.end() && it->second.first) res->priSucc++;
            }
        }
        res->priorityPct = res->priTot > 0 ? ((double)res->priSucc / res->priTot) * 100.0 : 0.0;

        // Log to ML Optimizer if available
        if (!g_mlExePath.empty() && FileExistsW(g_mlExePath)) {
            wchar_t mlArgs[2048];
            swprintf_s(mlArgs, L"add %s %.2f %.2f %d %d",
                QuoteArgW(Utf8ToUtf16(res->strategy)).c_str(),
                res->overallPct, res->priorityPct, res->successCount, res->totalCount);
            RunHiddenCapture(g_mlExePath, mlArgs, 4000);
        }

        PostMessageW(g_hMainWnd, WM_TEST_STRAT_DONE, 0, (LPARAM)res);
    }

    PostMessageW(g_hMainWnd, WM_TEST_FINISHED, 0, 0);
}

// ============================================================================
// GUI Actions
// ============================================================================
static void SetControlsEnabledForTest(bool enabled) {
    EnableWindow(g_hBtnStart, enabled);
    EnableWindow(g_hBtnStop, !enabled);
    EnableWindow(g_hEditPath, enabled);
    EnableWindow(g_hBtnBrowse, enabled);
    EnableWindow(g_hEditSni, enabled);
    EnableWindow(g_hEditPort, enabled);
    EnableWindow(g_hEditConc, enabled);
    EnableWindow(g_hEditTimeout, enabled);
    EnableWindow(g_hEditDelay, enabled);
    EnableWindow(g_hEditNewDom, enabled);
    EnableWindow(g_hBtnAddDom, enabled);
    EnableWindow(g_hBtnRemDom, enabled);
    EnableWindow(g_hBtnResetDom, enabled);
    EnableWindow(g_hBtnAddYt, enabled);
    EnableWindow(g_hBtnOnlyYt, enabled);
}

static void StartTesting() {
    if (g_isTesting.load()) return;

    std::wstring byedpiPath = Utf8ToUtf16(GetEditTextA(g_hEditPath));
    if (!FileExistsW(byedpiPath)) {
        MessageBoxW(g_hMainWnd, (L"Исполняемый файл zdpi.exe не найден:\n" + byedpiPath).c_str(), L"Ошибка", MB_ICONERROR);
        return;
    }
    if (g_domains.empty()) {
        MessageBoxW(g_hMainWnd, L"Список проверяемых доменов пуст.", L"Нет доменов", MB_ICONWARNING);
        return;
    }

    TestOptions opts;
    opts.byedpiPath = byedpiPath;
    opts.sni = GetEditTextA(g_hEditSni);
    if (opts.sni.empty()) opts.sni = "google.com";
    opts.port = atoi(GetEditTextA(g_hEditPort).c_str());
    if (opts.port <= 0) opts.port = 1080;
    opts.concurrency = std::max(1, std::min(50, atoi(GetEditTextA(g_hEditConc).c_str())));
    opts.timeout = std::max(0.5, std::min(30.0, atof(GetEditTextA(g_hEditTimeout).c_str())));
    opts.delay = std::max(0.0, std::min(5.0, atof(GetEditTextA(g_hEditDelay).c_str())));
    opts.strategies = g_strategies;
    opts.sites = g_domains;
    opts.prioritySites = g_prioritySites;

    g_results.clear();
    ListView_DeleteAllItems(g_hLvResults);
    ListView_DeleteAllItems(g_hLvDetails);
    SendMessageW(g_hProgress, PBM_SETRANGE, 0, MAKELPARAM(0, (int)g_strategies.size()));
    SendMessageW(g_hProgress, PBM_SETPOS, 0, 0);
    SetWindowTextW(g_hLblStatus, L"Инициализация тестирования...");

    SetControlsEnabledForTest(false);
    EnableWindow(g_hBtnApply, FALSE);
    EnableWindow(g_hBtnCopy, FALSE);

    g_isTesting = true;
    g_cancelRequested = false;
    std::thread(RunTestingWorker, opts).detach();
}

static void ApplySelectedStrategy(const std::string& strat) {
    std::string sni = GetEditTextA(g_hEditSni);
    if (sni.empty()) sni = "google.com";
    std::string finalParams = ReplaceAllA(strat, "{sni}", sni);

    auto toks = ShellSplit(finalParams);
    bool hasPort = false;
    for (const auto& t : toks) {
        if (t == "-p" || t == "--port" || (t.size() > 2 && t.rfind("-p", 0) == 0 && isdigit((unsigned char)t[2]))) {
            hasPort = true;
            break;
        }
    }
    if (!hasPort) finalParams = "-p 1780 " + finalParams;

    std::wstring exePath = Utf8ToUtf16(GetEditTextA(g_hEditPath));
    std::wstring fullCmd = L"\"" + exePath + L"\" " + Utf8ToUtf16(finalParams);
    CopyToClipboardW(fullCmd);

    bool saved = SaveStrategyToConfigJson(finalParams);
    std::wstring msg = L"Стратегия выбрана и скопирована в буфер обмена!\n\nПараметры:\n" + Utf8ToUtf16(finalParams) + L"\n\n";
    msg += saved ? L"Также параметры сохранены в конфигурацию ToInet-MAX." : L"Вы можете вставить команду в ярлык запуска zdpi.";
    MessageBoxW(g_hMainWnd, msg.c_str(), L"Стратегия применена", MB_ICONINFORMATION);
}

static void OnGenerateAiClicked() {
    if (g_mlExePath.empty() || !FileExistsW(g_mlExePath)) {
        MessageBoxW(g_hMainWnd, L"Модуль ML (zdpi_ml_optimizer.exe) недоступен.", L"Ошибка", MB_ICONWARNING);
        return;
    }
    DWORD code = 1;
    std::string out = RunHiddenCapture(g_mlExePath, L"generate 15", 10000, &code);
    size_t s = out.find('['), e = out.rfind(']');
    if (code == 0 && s != std::string::npos && e != std::string::npos && e > s) {
        g_aiStrategies = ParseAiJsonArray(out.substr(s, e - s + 1));
    } else {
        g_aiStrategies.clear();
    }

    ListView_DeleteAllItems(g_hLvAi);
    for (size_t i = 0; i < g_aiStrategies.size(); ++i) {
        wchar_t buf[64];
        swprintf_s(buf, L"%d", (int)i + 1);
        LVITEMW lvi = {};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = (int)i;
        lvi.pszText = buf;
        ListView_InsertItem(g_hLvAi, &lvi);

        swprintf_s(buf, L"%.1f%%", g_aiStrategies[i].predictedScore);
        ListView_SetItemText(g_hLvAi, (int)i, 1, buf);
        std::wstring ws = Utf8ToUtf16(g_aiStrategies[i].strategy);
        std::wstring wr = Utf8ToUtf16(g_aiStrategies[i].reason);
        ListView_SetItemText(g_hLvAi, (int)i, 2, (LPWSTR)ws.c_str());
        ListView_SetItemText(g_hLvAi, (int)i, 3, (LPWSTR)wr.c_str());
    }

    if (!g_aiStrategies.empty()) {
        ListView_SetItemState(g_hLvAi, 0, LVIS_SELECTED, LVIS_SELECTED);
        SetWindowTextW(g_hLblStatus, (L"ИИ сгенерировал " + std::to_wstring(g_aiStrategies.size()) + L" стратегий.").c_str());
    } else {
        SetWindowTextW(g_hLblStatus, L"ИИ не нашел новых стратегий. Запустите тесты для расширения опыта.");
    }
}

// ============================================================================
// Custom Drawing & Window Procedure
// ============================================================================
static void SwitchTab(int tabIdx) {
    for (HWND h : g_tab0Controls) ShowWindow(h, tabIdx == 0 ? SW_SHOW : SW_HIDE);
    for (HWND h : g_tab1Controls) ShowWindow(h, tabIdx == 1 ? SW_SHOW : SW_HIDE);
}

static void DrawCustomButton(LPDRAWITEMSTRUCT dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool hovered = (dis->hwndItem == g_hoveredBtn) && !disabled;

    COLORREF bg = RGB(45, 45, 45);
    COLORREF border = RGB(61, 61, 61);
    COLORREF txtCol = RGB(255, 255, 255);

    int id = dis->CtlID;
    if (disabled) {
        bg = RGB(34, 34, 34); border = RGB(42, 42, 42); txtCol = RGB(102, 102, 102);
    } else if (id == IDC_BTN_START) {
        bg = hovered ? RGB(53, 76, 57) : RGB(43, 61, 46);
        border = RGB(62, 88, 66);
    } else if (id == IDC_BTN_STOP) {
        bg = hovered ? RGB(76, 53, 53) : RGB(61, 43, 43);
        border = RGB(88, 62, 62);
    } else if (id == IDC_BTN_APPLY || id == IDC_BTN_AI_APPLY) {
        bg = hovered ? RGB(53, 69, 92) : RGB(46, 59, 78);
        border = RGB(62, 80, 106);
    } else if (id == IDC_BTN_COPY) {
        bg = hovered ? RGB(71, 62, 94) : RGB(58, 51, 77);
        border = RGB(78, 68, 102);
    } else if (id == IDC_BTN_ML_GEN) {
        bg = hovered ? RGB(53, 76, 70) : RGB(43, 61, 57);
        border = RGB(62, 88, 80);
    } else if (hovered) {
        bg = RGB(61, 61, 61); border = RGB(85, 85, 85);
    }
    if (pressed && !disabled) bg = RGB(32, 32, 32);

    HBRUSH hBr = CreateSolidBrush(bg);
    HPEN hPen = CreatePen(PS_SOLID, 1, border);
    HBRUSH oBr = (HBRUSH)SelectObject(hdc, hBr);
    HPEN oPen = (HPEN)SelectObject(hdc, hPen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 5, 5);
    SelectObject(hdc, oBr);
    SelectObject(hdc, oPen);
    DeleteObject(hBr);
    DeleteObject(hPen);

    wchar_t text[128] = { 0 };
    GetWindowTextW(dis->hwndItem, text, 128);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, txtCol);
    HFONT oFnt = (HFONT)SelectObject(hdc, g_hFontBold);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oFnt);
}

static LRESULT CALLBACK BtnSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (msg == WM_MOUSEMOVE) {
        if (g_hoveredBtn != hwnd) {
            g_hoveredBtn = hwnd;
            InvalidateRect(hwnd, NULL, FALSE);
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
        }
    } else if (msg == WM_MOUSELEAVE) {
        if (g_hoveredBtn == hwnd) {
            g_hoveredBtn = NULL;
            InvalidateRect(hwnd, NULL, FALSE);
        }
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void SetupListViewDark(HWND hLv, HWND* outHdr = NULL) {
    SetWindowTheme(hLv, L"DarkMode_Explorer", NULL);
    ListView_SetBkColor(hLv, g_colCard);
    ListView_SetTextBkColor(hLv, g_colCard);
    ListView_SetTextColor(hLv, g_colText);
    ListView_SetExtendedListViewStyle(hLv, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    HWND hHdr = ListView_GetHeader(hLv);
    if (hHdr) {
        SetWindowTheme(hHdr, L"", L"");
        if (outHdr) *outHdr = hHdr;
    }
}

static LRESULT CALLBACK TabSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) {
    if (msg == WM_ERASEBKGND) {
        HDC hdc = (HDC)wParam;
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect(hdc, &rc, g_hBrushBg);
        return 1;
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static void DrawCustomTab(LPDRAWITEMSTRUCT dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool selected = (dis->itemState & ODS_SELECTED) != 0;

    COLORREF bg = selected ? RGB(34, 34, 34) : RGB(42, 42, 42);
    HBRUSH hBr = CreateSolidBrush(bg);
    FillRect(hdc, &rc, hBr);
    DeleteObject(hBr);

    if (selected) {
        RECT bar = { rc.left, rc.bottom - 3, rc.right, rc.bottom };
        HBRUSH hAcc = CreateSolidBrush(RGB(90, 138, 96));
        FillRect(hdc, &bar, hAcc);
        DeleteObject(hAcc);
    }

    wchar_t text[128] = { 0 };
    TCITEMW tci = {};
    tci.mask = TCIF_TEXT;
    tci.pszText = text;
    tci.cchTextMax = 128;
    TabCtrl_GetItem(dis->hwndItem, dis->itemID, &tci);

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, selected ? RGB(255, 255, 255) : RGB(160, 160, 160));
    HFONT oFnt = (HFONT)SelectObject(hdc, g_hFontBold);
    DrawTextW(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oFnt);
}

static HWND MakeBtn(HWND parent, int id, const wchar_t* text, int x, int y, int w, int h) {
    HWND btn = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
        x, y, w, h, parent, (HMENU)(UINT_PTR)id, GetModuleHandleW(NULL), NULL);
    SetWindowSubclass(btn, BtnSubclassProc, 1, 0);
    return btn;
}

static HWND MakeLabel(HWND parent, const wchar_t* text, int x, int y, int w, int h, HFONT font = NULL) {
    HWND lbl = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE,
        x, y, w, h, parent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(lbl, WM_SETFONT, (WPARAM)(font ? font : g_hFontNormal), TRUE);
    return lbl;
}

static HWND MakeEdit(HWND parent, int id, const wchar_t* text, int x, int y, int w, int h, DWORD extra = 0) {
    HWND ed = CreateWindowExW(0, L"EDIT", text, WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | extra,
        x, y, w, h, parent, (HMENU)(UINT_PTR)id, GetModuleHandleW(NULL), NULL);
    SetWindowTheme(ed, L"DarkMode_Explorer", NULL);
    SendMessageW(ed, WM_SETFONT, (WPARAM)g_hFontNormal, TRUE);
    return ed;
}

static HWND MakeGroupBox(HWND parent, const wchar_t* text, int x, int y, int w, int h) {
    HWND grp = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_GROUPBOX,
        x, y, w, h, parent, NULL, GetModuleHandleW(NULL), NULL);
    SetWindowTheme(grp, L"", L"");
    SendMessageW(grp, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
    g_groupBoxes.push_back(grp);
    return grp;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_hMainWnd = hwnd;
            BOOL dark = TRUE;
            DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark));

            g_hFontTitle = CreateFontW(-22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_hFontNormal = CreateFontW(-13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_hFontBold = CreateFontW(-13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
            g_hFontItalic = CreateFontW(-13, 0, 0, 0, FW_NORMAL, TRUE, FALSE, FALSE, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");

            g_hBrushBg = CreateSolidBrush(g_colBg);
            g_hBrushCard = CreateSolidBrush(g_colCard);
            g_hBrushEdit = CreateSolidBrush(g_colEdit);

            // Title
            MakeLabel(hwnd, L"Тестер стратегий zDPI", 15, 10, 400, 30, g_hFontTitle);

            // --- LEFT PANEL (x=15..355, w=340) ---
            MakeGroupBox(hwnd, L"Параметры проверки", 15, 45, 340, 195);

            MakeLabel(hwnd, L"Путь к zdpi.exe:", 27, 68, 200, 18);
            std::wstring zdpiDef = FindZdpiExecutable();
            g_hEditPath = MakeEdit(hwnd, IDC_EDIT_PATH, zdpiDef.c_str(), 27, 88, 235, 25);
            g_hBtnBrowse = MakeBtn(hwnd, IDC_BTN_BROWSE, L"Обзор", 268, 88, 75, 25);

            MakeLabel(hwnd, L"SNI для {sni}:", 27, 120, 145, 18);
            g_hEditSni = MakeEdit(hwnd, IDC_EDIT_SNI, L"google.com", 27, 140, 150, 25);
            MakeLabel(hwnd, L"Порт SOCKS5:", 188, 120, 145, 18);
            g_hEditPort = MakeEdit(hwnd, IDC_EDIT_PORT, L"1080", 188, 140, 155, 25);

            MakeLabel(hwnd, L"Потоков:", 27, 172, 95, 18);
            g_hEditConc = MakeEdit(hwnd, IDC_EDIT_CONC, L"10", 27, 192, 95, 25);
            MakeLabel(hwnd, L"Таймаут (с):", 132, 172, 95, 18);
            g_hEditTimeout = MakeEdit(hwnd, IDC_EDIT_TIMEOUT, L"4.0", 132, 192, 95, 25);
            MakeLabel(hwnd, L"Задержка (с):", 237, 172, 105, 18);
            g_hEditDelay = MakeEdit(hwnd, IDC_EDIT_DELAY, L"0.2", 237, 192, 106, 25);

            MakeGroupBox(hwnd, L"Проверяемые домены (отметьте приоритетные)", 15, 250, 340, 430);

            g_hLvDomains = CreateWindowExW(0, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
                27, 275, 316, 290, hwnd, (HMENU)IDC_LV_DOMAINS, GetModuleHandleW(NULL), NULL);
            SetWindowTheme(g_hLvDomains, L"DarkMode_Explorer", NULL);
            ListView_SetBkColor(g_hLvDomains, g_colCard);
            ListView_SetTextBkColor(g_hLvDomains, g_colCard);
            ListView_SetTextColor(g_hLvDomains, g_colText);
            ListView_SetExtendedListViewStyle(g_hLvDomains, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
            LVCOLUMNW lvcDom = {};
            lvcDom.mask = LVCF_WIDTH;
            lvcDom.cx = 290;
            ListView_InsertColumn(g_hLvDomains, 0, &lvcDom);
            RefreshDomainsListView();

            g_hEditNewDom = MakeEdit(hwnd, IDC_EDIT_NEWDOM, L"", 27, 573, 215, 26);
            g_hBtnAddDom = MakeBtn(hwnd, IDC_BTN_ADDDOM, L"Добавить", 248, 573, 95, 26);
            g_hBtnRemDom = MakeBtn(hwnd, IDC_BTN_REMDOM, L"Удалить выбранный", 27, 607, 155, 28);
            g_hBtnResetDom = MakeBtn(hwnd, IDC_BTN_RESETDOM, L"Все (сброс)", 188, 607, 155, 28);
            g_hBtnAddYt = MakeBtn(hwnd, IDC_BTN_ADDYT, L"+ YouTube && CDN", 27, 641, 155, 28);
            g_hBtnOnlyYt = MakeBtn(hwnd, IDC_BTN_ONLYYT, L"Только YouTube", 188, 641, 155, 28);

            // --- RIGHT PANEL (x=370..1050, w=680) ---
            g_hBtnStart = MakeBtn(hwnd, IDC_BTN_START, L"Запустить проверку", 370, 48, 335, 32);
            g_hBtnStop = MakeBtn(hwnd, IDC_BTN_STOP, L"Остановить", 715, 48, 335, 32);
            EnableWindow(g_hBtnStop, FALSE);

            g_hProgress = CreateWindowExW(0, PROGRESS_CLASSW, NULL, WS_CHILD | WS_VISIBLE | PBS_SMOOTH,
                370, 88, 680, 22, hwnd, (HMENU)IDC_PROGRESS, GetModuleHandleW(NULL), NULL);
            SetWindowTheme(g_hProgress, L"", L"");
            SendMessageW(g_hProgress, PBM_SETBKCOLOR, 0, (LPARAM)RGB(34, 34, 34));
            SendMessageW(g_hProgress, PBM_SETBARCOLOR, 0, (LPARAM)RGB(62, 110, 72));

            std::wstring initSt = L"Нажмите 'Запустить проверку' для старта. В списке " + std::to_wstring(g_strategies.size()) + L" стратегий.";
            g_hLblStatus = MakeLabel(hwnd, initSt.c_str(), 370, 116, 680, 20, g_hFontItalic);

            g_hTabs = CreateWindowExW(0, WC_TABCONTROLW, L"", WS_CHILD | WS_VISIBLE | TCS_TABS | TCS_OWNERDRAWFIXED,
                370, 142, 680, 28, hwnd, (HMENU)IDC_TABS, GetModuleHandleW(NULL), NULL);
            SetWindowSubclass(g_hTabs, TabSubclassProc, 1, 0);
            SendMessageW(g_hTabs, WM_SETFONT, (WPARAM)g_hFontBold, TRUE);
            TCITEMW tie = {};
            tie.mask = TCIF_TEXT;
            tie.pszText = (LPWSTR)L"Результаты тестов";
            TabCtrl_InsertItem(g_hTabs, 0, &tie);
            tie.pszText = (LPWSTR)L"ИИ-Оптимизатор";
            TabCtrl_InsertItem(g_hTabs, 1, &tie);

            // TAB 0: Testing Results
            HWND grpRes = MakeGroupBox(hwnd, L"Таблица результатов (клик по заголовку для сортировки)", 370, 175, 680, 275);
            g_tab0Controls.push_back(grpRes);

            g_hLvResults = CreateWindowExW(0, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
                380, 198, 660, 242, hwnd, (HMENU)IDC_LV_RESULTS, GetModuleHandleW(NULL), NULL);
            SetupListViewDark(g_hLvResults, &g_hHdrResults);
            g_tab0Controls.push_back(g_hLvResults);

            struct ColDef { const wchar_t* title; int w; };
            ColDef resCols[] = {
                { L"#", 35 }, { L"Успешность (все)", 110 }, { L"Успешность (приор.)", 125 },
                { L"Успешно", 70 }, { L"Тест PIP", 65 }, { L"Параметры стратегии", 235 }
            };
            for (int c = 0; c < 6; ++c) {
                LVCOLUMNW lvc = {};
                lvc.mask = LVCF_TEXT | LVCF_WIDTH;
                lvc.cx = resCols[c].w;
                lvc.pszText = (LPWSTR)resCols[c].title;
                ListView_InsertColumn(g_hLvResults, c, &lvc);
            }

            HWND grpDet = MakeGroupBox(hwnd, L"Подробный лог доменов для выбранной стратегии", 370, 458, 680, 175);
            g_tab0Controls.push_back(grpDet);

            g_hLvDetails = CreateWindowExW(0, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL,
                380, 480, 660, 144, hwnd, (HMENU)IDC_LV_DETAILS, GetModuleHandleW(NULL), NULL);
            SetupListViewDark(g_hLvDetails);
            g_tab0Controls.push_back(g_hLvDetails);
            LVCOLUMNW lvcDet = {}; lvcDet.mask = LVCF_WIDTH; lvcDet.cx = 635;
            ListView_InsertColumn(g_hLvDetails, 0, &lvcDet);

            g_hBtnApply = MakeBtn(hwnd, IDC_BTN_APPLY, L"Применить как основную стратегию zDPI", 370, 642, 360, 38);
            g_hBtnCopy = MakeBtn(hwnd, IDC_BTN_COPY, L"Скопировать команду", 738, 642, 160, 38);
            g_hBtnAiQuick = MakeBtn(hwnd, IDC_BTN_AI_QUICK, L"Подобрать через ИИ", 906, 642, 144, 38);
            EnableWindow(g_hBtnApply, FALSE);
            EnableWindow(g_hBtnCopy, FALSE);
            g_tab0Controls.push_back(g_hBtnApply);
            g_tab0Controls.push_back(g_hBtnCopy);
            g_tab0Controls.push_back(g_hBtnAiQuick);

            // TAB 1: AI / ML Optimizer
            HWND grpMl = MakeGroupBox(hwnd, L"Статус модели машинного обучения (AI Strategy Engine)", 370, 175, 680, 120);
            g_tab1Controls.push_back(grpMl);

            g_hLblMlStatus = MakeLabel(hwnd, L"Загрузка...", 382, 200, 656, 20);
            g_hLblMlFactors = MakeLabel(hwnd, L"", 382, 224, 656, 22, g_hFontItalic);
            g_hBtnMlTrain = MakeBtn(hwnd, IDC_BTN_ML_TRAIN, L"Переобучить модель ИИ", 382, 254, 320, 30);
            g_hBtnMlGen = MakeBtn(hwnd, IDC_BTN_ML_GEN, L"Сгенерировать стратегии с ИИ", 714, 254, 324, 30);
            g_tab1Controls.push_back(g_hLblMlStatus);
            g_tab1Controls.push_back(g_hLblMlFactors);
            g_tab1Controls.push_back(g_hBtnMlTrain);
            g_tab1Controls.push_back(g_hBtnMlGen);

            HWND grpAiTbl = MakeGroupBox(hwnd, L"Стратегии, синтезированные искусственным интеллектом", 370, 305, 680, 328);
            g_tab1Controls.push_back(grpAiTbl);

            g_hLvAi = CreateWindowExW(0, WC_LISTVIEWW, L"",
                WS_CHILD | WS_VISIBLE | WS_BORDER | LVS_REPORT | LVS_SINGLESEL,
                380, 328, 660, 295, hwnd, (HMENU)IDC_LV_AI, GetModuleHandleW(NULL), NULL);
            SetupListViewDark(g_hLvAi, &g_hHdrAi);
            g_tab1Controls.push_back(g_hLvAi);

            ColDef aiCols[] = { { L"#", 35 }, { L"Прогноз", 85 }, { L"Стратегия", 340 }, { L"Обоснование ИИ", 180 } };
            for (int c = 0; c < 4; ++c) {
                LVCOLUMNW lvc = {};
                lvc.mask = LVCF_TEXT | LVCF_WIDTH;
                lvc.cx = aiCols[c].w;
                lvc.pszText = (LPWSTR)aiCols[c].title;
                ListView_InsertColumn(g_hLvAi, c, &lvc);
            }

            g_hBtnAiAddQ = MakeBtn(hwnd, IDC_BTN_AI_ADDQ, L"+ Добавить в очередь тестов", 370, 642, 280, 38);
            g_hBtnAiApply = MakeBtn(hwnd, IDC_BTN_AI_APPLY, L"Применить выбранную ИИ-стратегию", 660, 642, 390, 38);
            g_tab1Controls.push_back(g_hBtnAiAddQ);
            g_tab1Controls.push_back(g_hBtnAiApply);

            SwitchTab(0);
            UpdateMlTabState();
            break;
        }
        case WM_TEST_PROGRESS: {
            int total = (int)wParam;
            auto* p = (std::pair<int, std::wstring>*)lParam;
            SendMessageW(g_hProgress, PBM_SETPOS, p->first - 1, 0);
            std::wstring st = L"[" + std::to_wstring(p->first) + L"/" + std::to_wstring(total) + L"] Активная стратегия: " + p->second;
            SetWindowTextW(g_hLblStatus, st.c_str());
            delete p;
            break;
        }
        case WM_TEST_STRAT_DONE: {
            auto* r = (StrategyResult*)lParam;
            g_results.push_back(*r);
            int idx = (int)g_results.size() - 1;
            InsertResultRow(idx, g_results[idx]);
            ListView_EnsureVisible(g_hLvResults, idx, FALSE);
            delete r;
            break;
        }
        case WM_TEST_FINISHED: {
            g_isTesting = false;
            SetControlsEnabledForTest(true);
            SendMessageW(g_hProgress, PBM_SETPOS, (WPARAM)g_strategies.size(), 0);

            if (!g_results.empty()) {
                std::sort(g_results.begin(), g_results.end(), [](const StrategyResult& a, const StrategyResult& b) {
                    if (a.priorityPct != b.priorityPct) return a.priorityPct > b.priorityPct;
                    return a.overallPct > b.overallPct;
                });
                RefreshResultsListView();
                const auto& best = g_results[0];
                if (best.priorityPct > 0.0 || best.overallPct > 0.0) {
                    wchar_t buf[512];
                    swprintf_s(buf, L"Лучшая стратегия: %s (Приоритет: %.1f%%, Всего: %.1f%%)",
                        Utf8ToUtf16(best.strategy).c_str(), best.priorityPct, best.overallPct);
                    SetWindowTextW(g_hLblStatus, buf);
                    ListView_SetItemState(g_hLvResults, 0, LVIS_SELECTED, LVIS_SELECTED);
                    ShowDetailsForRow(0);
                } else {
                    SetWindowTextW(g_hLblStatus, L"Ни одна из проверенных стратегий не сработала.");
                }
                UpdateMlTabState();
                MessageBoxW(hwnd, L"Тестирование всех стратегий завершено!", L"Проверка завершена", MB_ICONINFORMATION);
            } else {
                SetWindowTextW(g_hLblStatus, L"Проверка остановлена или не дала результатов.");
            }
            break;
        }
        case WM_NOTIFY: {
            LPNMHDR nm = (LPNMHDR)lParam;
            if (nm->idFrom == IDC_TABS && nm->code == TCN_SELCHANGE) {
                int sel = TabCtrl_GetCurSel(g_hTabs);
                SwitchTab(sel);
            } else if (nm->idFrom == IDC_LV_DOMAINS && nm->code == LVN_ITEMCHANGED) {
                LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lParam;
                if ((pnmv->uChanged & LVIF_STATE) && ((pnmv->uNewState ^ pnmv->uOldState) & LVIS_STATEIMAGEMASK)) {
                    if (pnmv->iItem >= 0 && pnmv->iItem < (int)g_domains.size()) {
                        bool checked = ListView_GetCheckState(g_hLvDomains, pnmv->iItem) != 0;
                        const std::string& dom = g_domains[pnmv->iItem];
                        auto it = std::find(g_prioritySites.begin(), g_prioritySites.end(), dom);
                        if (checked && it == g_prioritySites.end()) g_prioritySites.push_back(dom);
                        else if (!checked && it != g_prioritySites.end()) g_prioritySites.erase(it);
                        SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
                        RecalculatePriorityInResults();
                    }
                }
            } else if (nm->idFrom == IDC_LV_RESULTS && nm->code == LVN_ITEMCHANGED) {
                LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lParam;
                if ((pnmv->uChanged & LVIF_STATE) && (pnmv->uNewState & LVIS_SELECTED)) {
                    ShowDetailsForRow(pnmv->iItem);
                }
            } else if (nm->idFrom == IDC_LV_RESULTS && nm->code == LVN_COLUMNCLICK) {
                LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lParam;
                int col = pnmv->iSubItem;
                if (g_sortCol == col) g_sortDesc = !g_sortDesc;
                else { g_sortCol = col; g_sortDesc = true; }
                std::sort(g_results.begin(), g_results.end(), [&](const StrategyResult& a, const StrategyResult& b) {
                    bool less = false;
                    if (col == 1) less = a.overallPct < b.overallPct;
                    else if (col == 2) less = a.priorityPct < b.priorityPct;
                    else if (col == 3) less = a.successCount < b.successCount;
                    else if (col == 4) less = (int)a.pipOk < (int)b.pipOk;
                    else less = a.strategy < b.strategy;
                    return g_sortDesc ? !less : less;
                });
                RefreshResultsListView();
            } else if ((nm->hwndFrom == g_hHdrResults || nm->hwndFrom == g_hHdrAi) && nm->code == NM_CUSTOMDRAW) {
                LPNMCUSTOMDRAW cd = (LPNMCUSTOMDRAW)lParam;
                if (cd->dwDrawStage == CDDS_PREPAINT) {
                    RECT hrc;
                    GetClientRect(nm->hwndFrom, &hrc);
                    HBRUSH hBr = CreateSolidBrush(RGB(45, 45, 45));
                    FillRect(cd->hdc, &hrc, hBr);
                    DeleteObject(hBr);
                    return CDRF_NOTIFYITEMDRAW;
                }
                if (cd->dwDrawStage == CDDS_ITEMPREPAINT) {
                    HDC hdc = cd->hdc;
                    RECT rc = cd->rc;
                    HBRUSH hBr = CreateSolidBrush(RGB(45, 45, 45));
                    FillRect(hdc, &rc, hBr);
                    DeleteObject(hBr);

                    HPEN hPen = CreatePen(PS_SOLID, 1, RGB(34, 34, 34));
                    HPEN oPen = (HPEN)SelectObject(hdc, hPen);
                    MoveToEx(hdc, rc.right - 1, rc.top, NULL);
                    LineTo(hdc, rc.right - 1, rc.bottom);
                    MoveToEx(hdc, rc.left, rc.bottom - 1, NULL);
                    LineTo(hdc, rc.right, rc.bottom - 1);
                    SelectObject(hdc, oPen);
                    DeleteObject(hPen);

                    wchar_t txt[128] = { 0 };
                    HDITEMW hdi = {};
                    hdi.mask = HDI_TEXT;
                    hdi.pszText = txt;
                    hdi.cchTextMax = 128;
                    Header_GetItem(nm->hwndFrom, (int)cd->dwItemSpec, &hdi);

                    SetBkMode(hdc, TRANSPARENT);
                    SetTextColor(hdc, g_colText);
                    HFONT oFnt = (HFONT)SelectObject(hdc, g_hFontBold);
                    rc.left += 6;
                    DrawTextW(hdc, txt, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                    SelectObject(hdc, oFnt);
                    return CDRF_SKIPDEFAULT;
                }
            } else if ((nm->idFrom == IDC_LV_RESULTS || nm->idFrom == IDC_LV_DETAILS || nm->idFrom == IDC_LV_AI) && nm->code == NM_CUSTOMDRAW) {
                LPNMLVCUSTOMDRAW cd = (LPNMLVCUSTOMDRAW)lParam;
                if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
                if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                    if (nm->idFrom == IDC_LV_DETAILS) {
                        cd->clrText = (cd->nmcd.lItemlParam == 1) ? RGB(168, 195, 168) : RGB(195, 168, 168);
                        return CDRF_NEWFONT;
                    }
                    return CDRF_NOTIFYSUBITEMDRAW;
                }
                if (cd->nmcd.dwDrawStage == (CDDS_ITEMPREPAINT | CDDS_SUBITEM)) {
                    int row = (int)cd->nmcd.dwItemSpec;
                    int sub = cd->iSubItem;
                    cd->clrText = g_colText;
                    if (nm->idFrom == IDC_LV_RESULTS && row >= 0 && row < (int)g_results.size()) {
                        if (sub == 1) {
                            double v = g_results[row].overallPct;
                            cd->clrText = v >= 80.0 ? RGB(168, 195, 168) : (v >= 40.0 ? RGB(195, 181, 168) : RGB(195, 168, 168));
                        } else if (sub == 2) {
                            double v = g_results[row].priorityPct;
                            cd->clrText = v >= 80.0 ? RGB(168, 195, 168) : (v >= 40.0 ? RGB(195, 181, 168) : RGB(195, 168, 168));
                        } else if (sub == 4) {
                            cd->clrText = g_results[row].pipOk ? RGB(168, 195, 168) : RGB(195, 168, 168);
                        }
                    } else if (nm->idFrom == IDC_LV_AI && row >= 0 && row < (int)g_aiStrategies.size()) {
                        if (sub == 1) {
                            double v = g_aiStrategies[row].predictedScore;
                            cd->clrText = v >= 80.0 ? RGB(168, 195, 168) : (v >= 50.0 ? RGB(195, 181, 168) : RGB(195, 168, 168));
                        } else if (sub == 3) {
                            cd->clrText = RGB(160, 192, 160);
                        }
                    }
                    return CDRF_NEWFONT;
                }
            }
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id == IDC_BTN_BROWSE) {
                wchar_t fileBuf[MAX_PATH] = { 0 };
                OPENFILENAMEW ofn = { sizeof(ofn) };
                ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = L"Executables (*.exe)\0*.exe\0All Files (*.*)\0*.*\0";
                ofn.lpstrFile = fileBuf;
                ofn.nMaxFile = MAX_PATH;
                ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
                if (GetOpenFileNameW(&ofn)) {
                    SetWindowTextW(g_hEditPath, fileBuf);
                    SetWindowTextW(g_hLblStatus, L"Путь к zDPI обновлен.");
                }
            } else if (id == IDC_BTN_ADDDOM) {
                std::string dom = ToLowerA(GetEditTextA(g_hEditNewDom));
                if (dom.empty()) break;
                if (dom.find('.') == std::string::npos || dom.size() < 4) {
                    MessageBoxW(hwnd, L"Введите корректное доменное имя (например, google.com).", L"Неверный домен", MB_ICONWARNING);
                    break;
                }
                if (std::find(g_domains.begin(), g_domains.end(), dom) != g_domains.end()) {
                    MessageBoxW(hwnd, L"Этот домен уже добавлен в список.", L"Домен уже есть", MB_ICONINFORMATION);
                    break;
                }
                g_domains.push_back(dom);
                g_prioritySites.push_back(dom);
                SaveLinesFile(g_sitesFile, "# Список сайтов/доменов для проверки ByeDPI стратегий", g_domains);
                SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
                RefreshDomainsListView();
                SetWindowTextW(g_hEditNewDom, L"");
                RecalculatePriorityInResults();
            } else if (id == IDC_BTN_REMDOM) {
                int sel = ListView_GetNextItem(g_hLvDomains, -1, LVNI_SELECTED);
                if (sel < 0 || sel >= (int)g_domains.size()) {
                    MessageBoxW(hwnd, L"Выберите домен из списка для удаления.", L"Выберите домен", MB_ICONINFORMATION);
                    break;
                }
                std::string dom = g_domains[sel];
                g_domains.erase(g_domains.begin() + sel);
                g_prioritySites.erase(std::remove(g_prioritySites.begin(), g_prioritySites.end(), dom), g_prioritySites.end());
                SaveLinesFile(g_sitesFile, "# Список сайтов/доменов для проверки ByeDPI стратегий", g_domains);
                SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
                RefreshDomainsListView();
                RecalculatePriorityInResults();
            } else if (id == IDC_BTN_RESETDOM) {
                if (MessageBoxW(hwnd, L"Восстановить полный список доменов по умолчанию?", L"Сбросить домены", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    g_domains.clear();
                    for (const char* s : kGeneralSites) g_domains.push_back(s);
                    for (const char* s : kYoutubeSites) g_domains.push_back(s);
                    for (const char* s : kGoogleVideoSites) g_domains.push_back(s);
                    g_prioritySites.clear();
                    for (const auto& d : g_domains) {
                        if (d.find("youtube") != std::string::npos || d.find("googlevideo") != std::string::npos || d.find("rutracker") != std::string::npos)
                            g_prioritySites.push_back(d);
                    }
                    SaveLinesFile(g_sitesFile, "# Список сайтов/доменов для проверки ByeDPI стратегий", g_domains);
                    SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
                    RefreshDomainsListView();
                    RecalculatePriorityInResults();
                }
            } else if (id == IDC_BTN_ADDYT) {
                int added = 0;
                auto addVec = [&](const char* arr[], size_t n) {
                    for (size_t i = 0; i < n; ++i) {
                        std::string s = arr[i];
                        if (std::find(g_domains.begin(), g_domains.end(), s) == g_domains.end()) {
                            g_domains.push_back(s);
                            g_prioritySites.push_back(s);
                            ++added;
                        }
                    }
                };
                addVec(kYoutubeSites, sizeof(kYoutubeSites) / sizeof(kYoutubeSites[0]));
                addVec(kGoogleVideoSites, sizeof(kGoogleVideoSites) / sizeof(kGoogleVideoSites[0]));
                SaveLinesFile(g_sitesFile, "# Список сайтов/доменов для проверки ByeDPI стратегий", g_domains);
                SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
                RefreshDomainsListView();
                RecalculatePriorityInResults();
                MessageBoxW(hwnd, (L"Добавлено " + std::to_wstring(added) + L" доменов YouTube/GoogleVideo!").c_str(), L"YouTube пресет", MB_ICONINFORMATION);
            } else if (id == IDC_BTN_ONLYYT) {
                if (MessageBoxW(hwnd, L"Заменить текущий список доменов на YouTube & GoogleVideo CDN?", L"Только YouTube", MB_YESNO | MB_ICONQUESTION) == IDYES) {
                    g_domains.clear();
                    for (const char* s : kYoutubeSites) g_domains.push_back(s);
                    for (const char* s : kGoogleVideoSites) g_domains.push_back(s);
                    g_prioritySites = g_domains;
                    SaveLinesFile(g_sitesFile, "# Список сайтов/доменов для проверки ByeDPI стратегий", g_domains);
                    SaveLinesFile(g_priorityFile, "# Список приоритетных сайтов для проверки", g_prioritySites);
                    RefreshDomainsListView();
                    RecalculatePriorityInResults();
                }
            } else if (id == IDC_BTN_START) {
                StartTesting();
            } else if (id == IDC_BTN_STOP) {
                g_cancelRequested = true;
                EnableWindow(g_hBtnStop, FALSE);
                SetWindowTextW(g_hLblStatus, L"Остановка тестирования...");
            } else if (id == IDC_BTN_APPLY) {
                int sel = ListView_GetNextItem(g_hLvResults, -1, LVNI_SELECTED);
                if (sel >= 0 && sel < (int)g_results.size()) ApplySelectedStrategy(g_results[sel].strategy);
            } else if (id == IDC_BTN_COPY) {
                int sel = ListView_GetNextItem(g_hLvResults, -1, LVNI_SELECTED);
                if (sel >= 0 && sel < (int)g_results.size()) {
                    std::string sni = GetEditTextA(g_hEditSni);
                    if (sni.empty()) sni = "google.com";
                    std::string fp = ReplaceAllA(g_results[sel].strategy, "{sni}", sni);
                    std::wstring full = L"\"" + Utf8ToUtf16(GetEditTextA(g_hEditPath)) + L"\" " + Utf8ToUtf16(fp);
                    CopyToClipboardW(full);
                    SetWindowTextW(g_hLblStatus, L"Команда запуска скопирована в буфер обмена!");
                    MessageBoxW(hwnd, (L"Команда скопирована:\n\n" + full).c_str(), L"Команда скопирована", MB_ICONINFORMATION);
                }
            } else if (id == IDC_BTN_AI_QUICK) {
                TabCtrl_SetCurSel(g_hTabs, 1);
                SwitchTab(1);
                OnGenerateAiClicked();
            } else if (id == IDC_BTN_ML_TRAIN) {
                UpdateMlTabState();
                MessageBoxW(hwnd, L"Данные модели ИИ обновлены.", L"ИИ-Оптимизатор", MB_ICONINFORMATION);
            } else if (id == IDC_BTN_ML_GEN) {
                OnGenerateAiClicked();
            } else if (id == IDC_BTN_AI_ADDQ) {
                if (g_aiStrategies.empty()) {
                    MessageBoxW(hwnd, L"Сначала нажмите 'Сгенерировать стратегии с ИИ'.", L"Нет стратегий", MB_ICONINFORMATION);
                    break;
                }
                int added = 0;
                for (const auto& item : g_aiStrategies) {
                    if (std::find(g_strategies.begin(), g_strategies.end(), item.strategy) == g_strategies.end()) {
                        g_strategies.push_back(item.strategy);
                        ++added;
                    }
                }
                SaveLinesFile(g_strategiesFile, "# Список стратегий ByeDPI для тестирования", g_strategies);
                MessageBoxW(hwnd, (L"Добавлено " + std::to_wstring(added) + L" ИИ-стратегий в очередь тестирования!").c_str(), L"Добавлено", MB_ICONINFORMATION);
                TabCtrl_SetCurSel(g_hTabs, 0);
                SwitchTab(0);
            } else if (id == IDC_BTN_AI_APPLY) {
                int sel = ListView_GetNextItem(g_hLvAi, -1, LVNI_SELECTED);
                if (sel >= 0 && sel < (int)g_aiStrategies.size()) ApplySelectedStrategy(g_aiStrategies[sel].strategy);
                else MessageBoxW(hwnd, L"Выберите строку в таблице ИИ-стратегий.", L"Выберите стратегию", MB_ICONWARNING);
            }
            break;
        }
        case WM_DRAWITEM: {
            LPDRAWITEMSTRUCT dis = (LPDRAWITEMSTRUCT)lParam;
            if (dis->CtlID == IDC_TABS) {
                DrawCustomTab(dis);
            } else {
                DrawCustomButton(dis);
            }
            return TRUE;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, g_colText);
            SetBkColor(hdc, g_colBg);
            return (LRESULT)g_hBrushBg;
        }
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, RGB(255, 255, 255));
            SetBkColor(hdc, g_colEdit);
            return (LRESULT)g_hBrushEdit;
        }
        case WM_ERASEBKGND: {
            HDC hdc = (HDC)wParam;
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, g_hBrushBg);
            return 1;
        }
        case WM_DESTROY: {
            g_cancelRequested = true;
            if (g_hFontTitle) DeleteObject(g_hFontTitle);
            if (g_hFontNormal) DeleteObject(g_hFontNormal);
            if (g_hFontBold) DeleteObject(g_hFontBold);
            if (g_hFontItalic) DeleteObject(g_hFontItalic);
            if (g_hBrushBg) DeleteObject(g_hBrushBg);
            if (g_hBrushCard) DeleteObject(g_hBrushCard);
            if (g_hBrushEdit) DeleteObject(g_hBrushEdit);
            PostQuitMessage(0);
            break;
        }
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// ============================================================================
// CLI Mode (replaces byedpi/byedpi_tester.py)
// ============================================================================
static int RunCliMode(int argc, wchar_t** argv) {
    if (!AttachConsole(ATTACH_PARENT_PROCESS)) AllocConsole();
    FILE* fOut = nullptr;
    freopen_s(&fOut, "CONOUT$", "w", stdout);
    freopen_s(&fOut, "CONOUT$", "w", stderr);

    std::wstring byedpiPath = FindZdpiExecutable();
    std::string sni = "google.com";
    std::string ip = "127.0.0.1";
    int port = 1080;
    int conc = 10;
    double timeout = 4.0;
    double delay = 0.2;
    bool verbose = false;
    std::vector<std::string> customSites;

    for (int i = 1; i < argc; ++i) {
        std::string a = Utf16ToUtf8(argv[i]);
        if ((a == "-b" || a == "--byedpi" || a == "--zdpi") && i + 1 < argc) byedpiPath = argv[++i];
        else if ((a == "-s" || a == "--sni") && i + 1 < argc) sni = Utf16ToUtf8(argv[++i]);
        else if (a == "--ip" && i + 1 < argc) ip = Utf16ToUtf8(argv[++i]);
        else if (a == "--port" && i + 1 < argc) port = atoi(Utf16ToUtf8(argv[++i]).c_str());
        else if ((a == "-c" || a == "--concurrency") && i + 1 < argc) conc = atoi(Utf16ToUtf8(argv[++i]).c_str());
        else if ((a == "-t" || a == "--timeout") && i + 1 < argc) timeout = atof(Utf16ToUtf8(argv[++i]).c_str());
        else if ((a == "-d" || a == "--delay") && i + 1 < argc) delay = atof(Utf16ToUtf8(argv[++i]).c_str());
        else if (a == "-v" || a == "--verbose") verbose = true;
        else if (a == "--sites" && i + 1 < argc) {
            std::istringstream iss(Utf16ToUtf8(argv[++i]));
            std::string tok;
            while (std::getline(iss, tok, ',')) {
                tok = TrimA(tok);
                if (!tok.empty()) customSites.push_back(tok);
            }
        }
    }

    std::vector<std::string> sites = customSites.empty() ? g_domains : customSites;
    printf("=== zDPI C++ Strategy Tester ===\n");
    printf("Strategies: %zu | Sites: %zu\n\n", g_strategies.size(), sites.size());

    std::vector<StrategyResult> results;
    for (size_t idx = 0; idx < g_strategies.size(); ++idx) {
        std::string cmd = ReplaceAllA(g_strategies[idx], "{sni}", "\"" + sni + "\"");
        printf("Strategy [%zu/%zu]: %s\n", idx + 1, g_strategies.size(), cmd.c_str());

        auto parsed = ShellSplit(cmd);
        std::string cip, cport;
        CheckIpAndPortInCmd(parsed, cip, cport);
        std::string pIp = cip.empty() ? ip : cip;
        int pPort = cport.empty() ? port : atoi(cport.c_str());

        std::vector<std::string> finalArgs;
        if (cip.empty()) { finalArgs.push_back("--ip"); finalArgs.push_back(pIp); }
        if (cport.empty()) { finalArgs.push_back("--port"); finalArgs.push_back(std::to_string(pPort)); }
        finalArgs.insert(finalArgs.end(), parsed.begin(), parsed.end());

        SubProc proc;
        StrategyResult r;
        r.strategy = g_strategies[idx];
        r.totalCount = (int)sites.size();
        if (!StartByeDPI(byedpiPath, finalArgs, proc)) {
            printf(" -> FAILED to spawn zdpi\n");
            results.push_back(r);
            continue;
        }
        std::string err;
        if (!WaitForProxyPort(proc, pIp, pPort, 3.0, err)) {
            printf(" -> ERROR: %s\n", err.c_str());
            StopByeDPI(proc);
            results.push_back(r);
            continue;
        }
        Sleep((DWORD)(delay * 1000.0));

        std::atomic<size_t> nextSite(0);
        std::mutex mtx;
        int nw = std::min<int>(conc, std::max<int>(1, (int)sites.size()));
        std::vector<std::thread> ths;
        for (int w = 0; w < nw; ++w) {
            ths.emplace_back([&]() {
                while (true) {
                    size_t si = nextSite.fetch_add(1);
                    if (si >= sites.size()) break;
                    auto pr = CheckUrl(pIp, pPort, "https://" + sites[si], timeout);
                    std::lock_guard<std::mutex> lk(mtx);
                    r.details[sites[si]] = pr;
                    if (pr.first) r.successCount++;
                }
            });
        }
        for (auto& t : ths) t.join();
        StopByeDPI(proc);
        Sleep(300);

        r.overallPct = r.totalCount > 0 ? ((double)r.successCount / r.totalCount) * 100.0 : 0.0;
        printf(" -> Result: %.1f%% (%d/%d)\n", r.overallPct, r.successCount, r.totalCount);
        if (verbose) {
            for (const auto& kv : r.details) {
                printf("    [%s] %-25s : %s\n", kv.second.first ? "OK" : "ERR", kv.first.c_str(), kv.second.second.c_str());
            }
        }
        results.push_back(r);
    }

    std::sort(results.begin(), results.end(), [](const StrategyResult& a, const StrategyResult& b) {
        return a.overallPct > b.overallPct;
    });
    printf("\nBest strategy: %s\n", (!results.empty() && results[0].overallPct > 0) ? results[0].strategy.c_str() : "None");
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    InitCommonControls();
    InitPaths();
    LoadAllLists();

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    bool cliMode = false;
    for (int i = 1; i < argc; ++i) {
        if (wcscmp(argv[i], L"--cli") == 0 || wcscmp(argv[i], L"-b") == 0 || wcscmp(argv[i], L"--byedpi") == 0 || wcscmp(argv[i], L"--zdpi") == 0) {
            cliMode = true;
            break;
        }
    }
    if (cliMode) {
        int rc = RunCliMode(argc, argv);
        LocalFree(argv);
        WSACleanup();
        return rc;
    }
    if (argv) LocalFree(argv);

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = kWndClass;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(g_colBg);

    std::wstring iconPath = g_rootDir + L"\\icon.ico";
    if (FileExistsW(iconPath)) {
        wc.hIcon = (HICON)LoadImageW(NULL, iconPath.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE);
        wc.hIconSm = (HICON)LoadImageW(NULL, iconPath.c_str(), IMAGE_ICON, 16, 16, LR_LOADFROMFILE);
    }
    RegisterClassExW(&wc);

    int winW = 1080, winH = 730;
    int posX = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int posY = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hwnd = CreateWindowExW(
        0, kWndClass, L"Тестер стратегий zDPI (Автономный)",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        posX, posY, winW, winH,
        NULL, NULL, hInstance, NULL
    );
    if (!hwnd) { WSACleanup(); return 1; }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    WSACleanup();
    return (int)msg.wParam;
}
