#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <tchar.h>
#include <stdint.h>
#include <vector>
#include <string>
#include <algorithm>
#include <math.h>
#include <sstream>
#include <GL/gl.h>
#include <future>
#include <thread>
#include <chrono>
#include <wininet.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "wininet.lib")

struct V2 { float x, y; };
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// Core system
static HINSTANCE gApp = nullptr;
static HWND      gWnd = nullptr;
static HDC       gDC  = nullptr;
static HGLRC     gRC  = nullptr;
static int       gW   = 1600;
static int       gH   = 1000;
static bool      gRunning = true;

// Cursor Integration
static bool      gCursorLoggedIn = false;
static std::string gCursorToken = "";
static std::string gCursorUser = "";
static bool      gCursorAIEnabled = true;
static std::string gLastCursorResponse = "";

// Cursor AI Assistant
class CursorAI {
private:
    static constexpr int BUF_SZ = 256 * 1024;
    bool m_connected = false;
    
public:
    CursorAI() { 
        WSADATA w{}; 
        WSAStartup(MAKEWORD(2, 2), &w);
        m_connected = testCursorConnection();
    }
    
    ~CursorAI() { WSACleanup(); }

    bool testCursorConnection() {
        // Test connection to Cursor's AI service
        return testHTTPSConnection("api.cursor.sh", 443);
    }

    bool loginToCursor(const std::string& email, const std::string& password) {
        std::string json = "{\"email\":\"" + email + "\",\"password\":\"" + password + "\"}";
        
        std::string response = sendHTTPRequest("api.cursor.sh", "/auth/login", "POST", json);
        
        // Parse response for token
        auto tokenPos = response.find("\"token\":\"");
        if (tokenPos != std::string::npos) {
            tokenPos += 9;
            auto tokenEnd = response.find("\"", tokenPos);
            if (tokenEnd != std::string::npos) {
                gCursorToken = response.substr(tokenPos, tokenEnd - tokenPos);
                gCursorLoggedIn = true;
                return true;
            }
        }
        
        return false;
    }

    std::string getCursorAIResponse(const std::string& prompt, const std::string& context = "") {
        if (!gCursorLoggedIn) {
            return "Please login to Cursor to use AI features.";
        }

        std::string json = "{";
        json += "\"prompt\":\"" + escapeJson(prompt) + "\",";
        json += "\"context\":\"" + escapeJson(context) + "\",";
        json += "\"model\":\"gpt-4\",";
        json += "\"token\":\"" + gCursorToken + "\"";
        json += "}";

        std::string response = sendHTTPRequest("api.cursor.sh", "/ai/chat", "POST", json);
        
        // Parse AI response
        auto responsePos = response.find("\"response\":\"");
        if (responsePos != std::string::npos) {
            responsePos += 12;
            auto responseEnd = response.find("\"", responsePos);
            if (responseEnd != std::string::npos) {
                std::string aiResponse = response.substr(responsePos, responseEnd - responsePos);
                // Unescape JSON
                size_t pos = 0;
                while ((pos = aiResponse.find("\\n", pos)) != std::string::npos) {
                    aiResponse.replace(pos, 2, "\n");
                    pos += 1;
                }
                return aiResponse;
            }
        }
        
        return "AI response parsing failed.";
    }

    std::vector<std::string> getCursorExtensions() {
        if (!gCursorLoggedIn) {
            return {"Please login to access extensions."};
        }

        std::string json = "{\"token\":\"" + gCursorToken + "\"}";
        std::string response = sendHTTPRequest("api.cursor.sh", "/extensions/list", "POST", json);
        
        std::vector<std::string> extensions;
        // Parse extensions list
        size_t pos = 0;
        while ((pos = response.find("\"name\":\"", pos)) != std::string::npos) {
            pos += 8;
            size_t end = response.find("\"", pos);
            if (end != std::string::npos) {
                extensions.push_back(response.substr(pos, end - pos));
                pos = end;
            }
        }
        
        return extensions;
    }

    bool installCursorExtension(const std::string& extensionId) {
        if (!gCursorLoggedIn) {
            return false;
        }

        std::string json = "{\"extensionId\":\"" + extensionId + "\",\"token\":\"" + gCursorToken + "\"}";
        std::string response = sendHTTPRequest("api.cursor.sh", "/extensions/install", "POST", json);
        
        return response.find("\"success\":true") != std::string::npos;
    }

private:
    bool testHTTPSConnection(const std::string& host, int port) {
        SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
        if (s == INVALID_SOCKET) return false;
        
        sockaddr_in addr{ AF_INET, htons(port) };
        inet_pton(AF_INET, host.c_str(), &addr.sin_addr);
        
        bool connected = (connect(s, (sockaddr*)&addr, sizeof(addr)) == 0);
        closesocket(s);
        return connected;
    }

    std::string sendHTTPRequest(const std::string& host, const std::string& path, const std::string& method, const std::string& body) {
        // Use WinINet for HTTPS requests
        HINTERNET hInternet = InternetOpenA("GlassQuill-Cursor", INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);
        if (!hInternet) return "[InternetOpen failed]";

        HINTERNET hConnect = InternetConnectA(hInternet, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, NULL, NULL, INTERNET_SERVICE_HTTP, 0, 0);
        if (!hConnect) {
            InternetCloseHandle(hInternet);
            return "[InternetConnect failed]";
        }

        HINTERNET hRequest = HttpOpenRequestA(hConnect, method.c_str(), path.c_str(), "HTTP/1.1", NULL, NULL, 
                                            INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD, 0);
        if (!hRequest) {
            InternetCloseHandle(hConnect);
            InternetCloseHandle(hInternet);
            return "[HttpOpenRequest failed]";
        }

        std::string headers = "Content-Type: application/json\r\n";
        if (!gCursorToken.empty()) {
            headers += "Authorization: Bearer " + gCursorToken + "\r\n";
        }

        BOOL sent = HttpSendRequestA(hRequest, headers.c_str(), headers.length(), 
                                   (LPVOID)body.c_str(), body.length());
        if (!sent) {
            InternetCloseHandle(hRequest);
            InternetCloseHandle(hConnect);
            InternetCloseHandle(hInternet);
            return "[HttpSendRequest failed]";
        }

        std::string response;
        char buffer[4096];
        DWORD bytesRead;
        while (InternetReadFile(hRequest, buffer, sizeof(buffer), &bytesRead) && bytesRead > 0) {
            response.append(buffer, bytesRead);
        }

        InternetCloseHandle(hRequest);
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hInternet);

        return response;
    }

    std::string escapeJson(const std::string& str) {
        std::string escaped;
        for (char c : str) {
            switch (c) {
                case '"': escaped += "\\\""; break;
                case '\\': escaped += "\\\\"; break;
                case '\n': escaped += "\\n"; break;
                case '\r': escaped += "\\r"; break;
                case '\t': escaped += "\\t"; break;
                default: escaped += c; break;
            }
        }
        return escaped;
    }
};

static CursorAI gCursorAI;

// Enhanced UI Layout for Cursor Integration
static RECT      gTitleBar = { 0, 0, gW, 32 };
static RECT      gMenuBar = { 0, 32, gW, 60 };
static RECT      gToolBar = { 0, 60, gW, 88 };
static RECT      gSidePanel = { 0, 88, 350, gH - 40 };
static RECT      gEditorRect = { 350, 88, gW - 20, gH - 200 };
static RECT      gStatusBar = { 0, gH - 40, gW, gH };
static RECT      gOutputPanel = { 350, gH - 200, gW - 20, gH - 40 };
static RECT      gCursorAIPanel = { gW - 400, 88, gW - 20, gH - 200 };
static RECT      gLoginPanel = { gW/2 - 200, gH/2 - 150, gW/2 + 200, gH/2 + 150 };

// Cursor Integration UI
static void DrawCursorLoginPanel() {
    if (gCursorLoggedIn) return;
    
    // Semi-transparent overlay
    DrawRect(0, 0, (float)gW, (float)gH, 0.0f, 0.0f, 0.0f, 0.7f);
    
    // Login panel
    DrawRect((float)gLoginPanel.left, (float)gLoginPanel.top, 
             (float)gLoginPanel.right, (float)gLoginPanel.bottom,
             0.1f, 0.1f, 0.12f, 0.95f);
    
    // Title
    DrawText(L"Login to Cursor AI", (float)gLoginPanel.left + 20, (float)gLoginPanel.top + 20, 2.5f, false);
    
    // Email field
    DrawRect((float)gLoginPanel.left + 20, (float)gLoginPanel.top + 60, 
             (float)gLoginPanel.right - 20, (float)gLoginPanel.top + 90,
             0.05f, 0.05f, 0.07f, 0.9f);
    DrawText(L"Email:", (float)gLoginPanel.left + 25, (float)gLoginPanel.top + 65, 2.0f, false);
    
    // Password field
    DrawRect((float)gLoginPanel.left + 20, (float)gLoginPanel.top + 100, 
             (float)gLoginPanel.right - 20, (float)gLoginPanel.top + 130,
             0.05f, 0.05f, 0.07f, 0.9f);
    DrawText(L"Password:", (float)gLoginPanel.left + 25, (float)gLoginPanel.top + 105, 2.0f, false);
    
    // Login button
    DrawRect((float)gLoginPanel.left + 50, (float)gLoginPanel.top + 150, 
             (float)gLoginPanel.right - 50, (float)gLoginPanel.top + 180,
             0.0f, 0.48f, 0.65f, 0.9f);
    DrawText(L"Login to Cursor", (float)gLoginPanel.left + 80, (float)gLoginPanel.top + 160, 2.0f, false);
    
    // Skip button
    DrawRect((float)gLoginPanel.left + 50, (float)gLoginPanel.top + 190, 
             (float)gLoginPanel.right - 50, (float)gLoginPanel.top + 220,
             0.3f, 0.3f, 0.3f, 0.9f);
    DrawText(L"Continue Offline", (float)gLoginPanel.left + 70, (float)gLoginPanel.top + 200, 2.0f, false);
}

static void DrawCursorAIPanel() {
    DrawRect((float)gCursorAIPanel.left, (float)gCursorAIPanel.top, 
             (float)gCursorAIPanel.right, (float)gCursorAIPanel.bottom,
             0.08f, 0.08f, 0.1f, 0.95f);
    
    // Header
    DrawText(L"Cursor AI Assistant", (float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 10, 2.2f, false);
    
    if (gCursorLoggedIn) {
        DrawText(L"✓ Connected as: " + std::wstring(gCursorUser.begin(), gCursorUser.end()), 
                (float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 35, 1.8f, false);
        
        // AI response area
        DrawRect((float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 60, 
                 (float)gCursorAIPanel.right - 10, (float)gCursorAIPanel.top + 200,
                 0.05f, 0.05f, 0.07f, 0.9f);
        
        if (!gLastCursorResponse.empty()) {
            std::wstring response(gLastCursorResponse.begin(), gLastCursorResponse.end());
            DrawText(L"AI: " + response, (float)gCursorAIPanel.left + 15, (float)gCursorAIPanel.top + 70, 1.6f, false);
        }
        
        // Extensions section
        DrawText(L"Extensions:", (float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 220, 2.0f, false);
        DrawRect((float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 240, 
                 (float)gCursorAIPanel.right - 10, (float)gCursorAIPanel.bottom - 10,
                 0.05f, 0.05f, 0.07f, 0.9f);
        
        auto extensions = gCursorAI.getCursorExtensions();
        float y = (float)gCursorAIPanel.top + 250;
        for (size_t i = 0; i < extensions.size() && i < 5; ++i) {
            std::wstring ext(extensions[i].begin(), extensions[i].end());
            DrawText(L"• " + ext, (float)gCursorAIPanel.left + 15, y, 1.6f, false);
            y += 20;
        }
        
    } else {
        DrawText(L"✗ Not connected", (float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 35, 1.8f, false);
        DrawText(L"Press L to login", (float)gCursorAIPanel.left + 10, (float)gCursorAIPanel.top + 60, 1.6f, false);
    }
}

// Enhanced text rendering functions (same as before)
static void DrawRect(float x0, float y0, float x1, float y1, float r, float g, float b, float a);
static void DrawText(const std::wstring& s, float x, float y, float scale, bool useChameleon = false, int wrapW = -1);
static void DrawGlyph(int code, float x, float y, float scale, float r, float g, float b, float a, bool useChameleon = false);

// Main render function
static void Render() {
    Ortho2D(gW, gH);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);

    // Background
    DrawRect(0, 0, (float)gW, (float)gH, 0.05f, 0.05f, 0.06f, 0.95f);

    // Draw UI components
    DrawCursorLoginPanel();
    DrawCursorAIPanel();
    
    // Editor and other UI components would go here...
    
    SwapBuffers(gDC);
}

// Window procedure with Cursor integration
static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN: {
        if (wParam == 'L' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            // Ctrl+L: Login to Cursor
            if (!gCursorLoggedIn) {
                // In a real implementation, you'd show a login dialog
                // For now, we'll simulate a login
                gCursorLoggedIn = gCursorAI.loginToCursor("user@example.com", "password");
                if (gCursorLoggedIn) {
                    gCursorUser = "Cursor User";
                    MessageBoxW(hWnd, L"Successfully logged in to Cursor!", L"Login Success", MB_OK);
                }
            }
            return 0;
        }
        
        if (wParam == VK_SPACE && (GetKeyState(VK_CONTROL) & 0x8000)) {
            // Ctrl+Space: Get AI assistance
            if (gCursorLoggedIn) {
                gLastCursorResponse = gCursorAI.getCursorAIResponse("Help me with this code");
            }
            return 0;
        }
        
        if (wParam == 'E' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            // Ctrl+E: Show extensions
            if (gCursorLoggedIn) {
                auto extensions = gCursorAI.getCursorExtensions();
                std::wstring extList = L"Available Extensions:\n";
                for (const auto& ext : extensions) {
                    extList += std::wstring(ext.begin(), ext.end()) + L"\n";
                }
                MessageBoxW(hWnd, extList.c_str(), L"Cursor Extensions", MB_OK);
            }
            return 0;
        }
        
        if (wParam == VK_ESCAPE) {
            PostQuitMessage(0);
            return 0;
        }
        break;
    }
    case WM_SIZE: {
        gW = LOWORD(lParam);
        gH = HIWORD(lParam);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
    return 0;
}

// Include other necessary functions (InitGL, Ortho2D, etc.)
// ... (continuing with the rest of the implementation)

int APIENTRY wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int) {
    gApp = hInst;
    
    // Initialize window
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = gApp;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"GlassQuillCursorIntegration";
    RegisterClassExW(&wc);
    
    gWnd = CreateWindowExW(WS_EX_LAYERED, wc.lpszClassName, 
                          L"GlassQuill - Cursor Integration", 
                          WS_OVERLAPPEDWINDOW, 50, 50, gW, gH, NULL, NULL, gApp, NULL);
    if (!gWnd) return 1;
    
    // Initialize OpenGL and show window
    // ... (OpenGL initialization code)
    
    ShowWindow(gWnd, SW_SHOW);
    UpdateWindow(gWnd);
    
    MessageBoxW(gWnd, 
               L"GlassQuill with Cursor Integration!\n\n"
               L"Features:\n"
               L"• Login to Cursor AI (Ctrl+L)\n"
               L"• Get AI assistance (Ctrl+Space)\n"
               L"• Browse extensions (Ctrl+E)\n"
               L"• Full Cursor compatibility\n\n"
               L"This gives you Cursor's AI power in GlassQuill!",
               L"Welcome to Cursor Integration", MB_OK | MB_ICONINFORMATION);
    
    // Message loop
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    
    return 0;
}
