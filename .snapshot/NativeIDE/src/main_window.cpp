#include "main_window.h"
#include "ide_application.h"
#include "project_manager.h"
#include "git_integration.h"
#include "editor_core.h"
#include "plugin_manager.h"
#include "resource.h"
#include <windowsx.h>
#include <shobjidl.h>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>

constexpr wchar_t WINDOW_CLASS_NAME[] = L"NativeIDEMainWindow";

MainWindow::MainWindow(IDEApplication* app) 
    : m_app(app), m_hWnd(nullptr), m_hEditor(nullptr), m_hProjectTree(nullptr),
      m_hOutputWindow(nullptr), m_hStatusBar(nullptr), m_hToolbar(nullptr),
      m_pD2DFactory(nullptr), m_pRenderTarget(nullptr), m_pDWriteFactory(nullptr),
      m_pTextFormat(nullptr), m_pTextBrush(nullptr), m_pBackgroundBrush(nullptr),
      m_isMaximized(false), m_treeWidth(250), m_outputHeight(150),
      m_draggingVerticalSplitter(false), m_draggingHorizontalSplitter(false),
      m_lastMouseX(0), m_lastMouseY(0) {
    
    memset(&m_windowRect, 0, sizeof(m_windowRect));
}

MainWindow::~MainWindow() {
    CleanupDirect2D();
}

bool MainWindow::Create() {
    RegisterWindowClass();
    
    // Calculate window position (centered on screen)
    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    int x = (screenWidth - IDE_WINDOW_DEFAULT_WIDTH) / 2;
    int y = (screenHeight - IDE_WINDOW_DEFAULT_HEIGHT) / 2;
    
    m_hWnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        WINDOW_CLASS_NAME,
        L"Native IDE",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        x, y,
        IDE_WINDOW_DEFAULT_WIDTH,
        IDE_WINDOW_DEFAULT_HEIGHT,
        nullptr,
        nullptr,
        m_app->GetInstance(),
        this
    );
    
    if (!m_hWnd) {
        return false;
    }
    
    return true;
}

void MainWindow::Show(int nCmdShow) {
    ShowWindow(m_hWnd, nCmdShow);
    UpdateWindow(m_hWnd);
}

void MainWindow::Close() {
    if (m_hWnd) {
        DestroyWindow(m_hWnd);
        m_hWnd = nullptr;
    }
}

void MainWindow::RegisterWindowClass() {
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = m_app->GetInstance();
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = WINDOW_CLASS_NAME;
    wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);
    
    RegisterClassExW(&wc);
}

LRESULT CALLBACK MainWindow::WindowProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    MainWindow* pThis = nullptr;
    
    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pcs = reinterpret_cast<CREATESTRUCT*>(lParam);
        pThis = reinterpret_cast<MainWindow*>(pcs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
        pThis->m_hWnd = hWnd;
    } else {
        pThis = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }
    
    if (pThis) {
        return pThis->HandleMessage(uMsg, wParam, lParam);
    }
    
    return DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

LRESULT MainWindow::HandleMessage(UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            OnCreate();
            return 0;
            
        case WM_DESTROY:
            OnDestroy();
            return 0;
            
        case WM_SIZE:
            OnSize(wParam, lParam);
            return 0;
            
        case WM_PAINT:
            OnPaint();
            return 0;
            
        case WM_COMMAND:
            OnCommand(wParam);
            return 0;
            
        case WM_KEYDOWN:
            OnKeyDown(wParam, lParam);
            return 0;
            
        case WM_LBUTTONDOWN:
            OnMouseDown(wParam, lParam);
            return 0;
            
        case WM_LBUTTONUP:
            OnMouseUp(wParam, lParam);
            return 0;
            
        case WM_MOUSEMOVE:
            OnMouseMove(wParam, lParam);
            return 0;
            
        case WM_SETCURSOR:
            if (OnSetCursor(lParam)) {
                return TRUE;
            }
            break;
            
        case WM_GETMINMAXINFO: {
            MINMAXINFO* pmmi = reinterpret_cast<MINMAXINFO*>(lParam);
            pmmi->ptMinTrackSize.x = IDE_WINDOW_MIN_WIDTH;
            pmmi->ptMinTrackSize.y = IDE_WINDOW_MIN_HEIGHT;
            return 0;
        }
        
        default:
            return DefWindowProcW(m_hWnd, uMsg, wParam, lParam);
    }
}

void MainWindow::OnCreate() {
    // Load saved layout settings
    LoadLayoutSettings();
    
    // Initialize Direct2D
    if (!InitializeDirect2D()) {
        MessageBoxW(m_hWnd, L"Failed to initialize Direct2D", L"Error", MB_OK | MB_ICONERROR);
        return;
    }
    
    // Initialize core IDE components
    if (!InitializeComponents()) {
        MessageBoxW(m_hWnd, L"Failed to initialize IDE components", L"Error", MB_OK | MB_ICONERROR);
        return;
    }
    
    // Create menu bar
    CreateMenuBar();
    
    // Create toolbar
    CreateToolbar();
    
    // Create status bar
    CreateStatusBar();
    
    // Create child windows
    CreateChildWindows();
    
    // Layout child windows
    LayoutChildWindows();
    
    // Set initial window title
    UpdateTitle();
}

void MainWindow::OnDestroy() {
    // Save layout settings before destroying
    SaveLayoutSettings();
    
    CleanupDirect2D();
    PostQuitMessage(0);
}

void MainWindow::OnSize(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(wParam);
    
    if (m_pRenderTarget) {
        D2D1_SIZE_U size = D2D1::SizeU(LOWORD(lParam), HIWORD(lParam));
        m_pRenderTarget->Resize(size);
    }
    
    // Update status bar
    if (m_hStatusBar) {
        SendMessage(m_hStatusBar, WM_SIZE, 0, 0);
    }
    
    // Adapt layout to new window size
    AdaptLayoutToWindowSize();
    
    // Layout child windows with new dimensions
    LayoutChildWindows();
}

void MainWindow::OnPaint() {
    PAINTSTRUCT ps;
    BeginPaint(m_hWnd, &ps);
    
    if (m_pRenderTarget) {
        m_pRenderTarget->BeginDraw();
        m_pRenderTarget->Clear(D2D1::ColorF(D2D1::ColorF::White));
        
        // TODO: Custom drawing code here
        
        HRESULT hr = m_pRenderTarget->EndDraw();
        if (hr == D2DERR_RECREATE_TARGET) {
            CleanupDirect2D();
            InitializeDirect2D();
        }
    }
    
    EndPaint(m_hWnd, &ps);
}

void MainWindow::OnCommand(WPARAM wParam) {
    int menuId = LOWORD(wParam);
    OnMenuCommand(menuId);
}

void MainWindow::OnMenuCommand(int menuId) {
    switch (menuId) {
        case IDM_FILE_NEW:
            // TODO: New file
            break;
            
        case IDM_FILE_OPEN:
            // TODO: Open file dialog
            break;
            
        case IDM_FILE_SAVE:
            m_app->SaveFile();
            break;
            
        case IDM_FILE_SAVE_AS:
            // TODO: Save as dialog
            break;
            
        case IDM_FILE_EXIT:
            Close();
            break;
            
        case IDM_BUILD_COMPILE:
            {
                auto result = m_app->CompileCurrentFile();
                AppendOutput(result.output + result.errors);
            }
            break;
            
        case IDM_BUILD_BUILD:
            {
                auto result = m_app->BuildProject();
                AppendOutput(result.output + result.errors);
            }
            break;
            
        case IDM_BUILD_RUN:
            // TODO: Run executable
            break;
            
        case IDM_HELP_ABOUT:
            MessageBoxW(m_hWnd, L"Native IDE v1.0\\nPortable C/C++ Development Environment", 
                       L"About Native IDE", MB_OK | MB_ICONINFORMATION);
            break;
    }
}

void MainWindow::OnKeyDown(WPARAM wParam, LPARAM lParam) {
    UNREFERENCED_PARAMETER(lParam);
    
    // Handle keyboard shortcuts
    bool ctrlPressed = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    
    if (ctrlPressed) {
        switch (wParam) {
            case 'N':
                OnMenuCommand(IDM_FILE_NEW);
                break;
            case 'O':
                OnMenuCommand(IDM_FILE_OPEN);
                break;
            case 'S':
                OnMenuCommand(IDM_FILE_SAVE);
                break;
            case VK_F5:
                OnMenuCommand(IDM_BUILD_RUN);
                break;
        }
    } else {
        switch (wParam) {
            case VK_F5:
                OnMenuCommand(IDM_BUILD_BUILD);
                break;
            case VK_F7:
                OnMenuCommand(IDM_BUILD_COMPILE);
                break;
        }
    }
}

bool MainWindow::InitializeDirect2D() {
    HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &m_pD2DFactory);
    if (FAILED(hr)) return false;
    
    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                            reinterpret_cast<IUnknown**>(&m_pDWriteFactory));
    if (FAILED(hr)) return false;
    
    RECT rc;
    GetClientRect(m_hWnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top);
    
    hr = m_pD2DFactory->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(m_hWnd, size),
        &m_pRenderTarget);
    if (FAILED(hr)) return false;
    
    hr = m_pDWriteFactory->CreateTextFormat(
        L"Consolas",
        nullptr,
        DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL,
        DWRITE_FONT_STRETCH_NORMAL,
        14.0f,
        L"",
        &m_pTextFormat);
    if (FAILED(hr)) return false;
    
    hr = m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::Black), &m_pTextBrush);
    if (FAILED(hr)) return false;
    
    hr = m_pRenderTarget->CreateSolidColorBrush(D2D1::ColorF(D2D1::ColorF::White), &m_pBackgroundBrush);
    if (FAILED(hr)) return false;
    
    return true;
}

void MainWindow::CleanupDirect2D() {
    if (m_pBackgroundBrush) { m_pBackgroundBrush->Release(); m_pBackgroundBrush = nullptr; }
    if (m_pTextBrush) { m_pTextBrush->Release(); m_pTextBrush = nullptr; }
    if (m_pTextFormat) { m_pTextFormat->Release(); m_pTextFormat = nullptr; }
    if (m_pRenderTarget) { m_pRenderTarget->Release(); m_pRenderTarget = nullptr; }
    if (m_pDWriteFactory) { m_pDWriteFactory->Release(); m_pDWriteFactory = nullptr; }
    if (m_pD2DFactory) { m_pD2DFactory->Release(); m_pD2DFactory = nullptr; }
}

bool MainWindow::CreateChildWindows() {
    // Create editor window (main text editor)
    m_hEditor = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_WANTRETURN,
        0, 0, 0, 0,
        m_hWnd,
        reinterpret_cast<HMENU>(IDC_EDITOR),
        m_app->GetInstance(),
        nullptr
    );
    
    // Create project tree view
    m_hProjectTree = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        WC_TREEVIEW,
        L"",
        WS_CHILD | WS_VISIBLE | TVS_HASLINES | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS,
        0, 0, 0, 0,
        m_hWnd,
        reinterpret_cast<HMENU>(IDC_PROJECT_TREE),
        m_app->GetInstance(),
        nullptr
    );
    
    // Create output window
    m_hOutputWindow = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
        0, 0, 0, 0,
        m_hWnd,
        reinterpret_cast<HMENU>(IDC_OUTPUT_WINDOW),
        m_app->GetInstance(),
        nullptr
    );
    
    return m_hEditor && m_hProjectTree && m_hOutputWindow;
}

void MainWindow::CreateMenuBar() {
    HMENU hMenubar = CreateMenu();
    
    // File menu
    HMENU hFileMenu = CreatePopupMenu();
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_NEW, L"&New\\tCtrl+N");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_OPEN, L"&Open...\\tCtrl+O");
    AppendMenuW(hFileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVE, L"&Save\\tCtrl+S");
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVE_AS, L"Save &As...");
    AppendMenuW(hFileMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_EXIT, L"E&xit");
    AppendMenuW(hMenubar, MF_POPUP, reinterpret_cast<UINT_PTR>(hFileMenu), L"&File");
    
    // Edit menu
    HMENU hEditMenu = CreatePopupMenu();
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_UNDO, L"&Undo\\tCtrl+Z");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_REDO, L"&Redo\\tCtrl+Y");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_CUT, L"Cu&t\\tCtrl+X");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_COPY, L"&Copy\\tCtrl+C");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_PASTE, L"&Paste\\tCtrl+V");
    AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_FIND, L"&Find...\\tCtrl+F");
    AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_REPLACE, L"&Replace...\\tCtrl+H");
    AppendMenuW(hMenubar, MF_POPUP, reinterpret_cast<UINT_PTR>(hEditMenu), L"&Edit");
    
    // Build menu
    HMENU hBuildMenu = CreatePopupMenu();
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_COMPILE, L"&Compile\\tF7");
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_BUILD, L"&Build\\tF5");
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_RUN, L"&Run\\tCtrl+F5");
    AppendMenuW(hBuildMenu, MF_STRING, IDM_BUILD_DEBUG, L"&Debug\\tF9");
    AppendMenuW(hMenubar, MF_POPUP, reinterpret_cast<UINT_PTR>(hBuildMenu), L"&Build");
    
    // Help menu
    HMENU hHelpMenu = CreatePopupMenu();
    AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, L"&About...");
    AppendMenuW(hMenubar, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelpMenu), L"&Help");
    
    SetMenu(m_hWnd, hMenubar);
}

void MainWindow::CreateToolbar() {
    m_hToolbar = CreateWindowExW(
        0,
        TOOLBARCLASSNAMEW,
        nullptr,
        WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT,
        0, 0, 0, 0,
        m_hWnd,
        reinterpret_cast<HMENU>(IDC_TOOLBAR),
        m_app->GetInstance(),
        nullptr
    );
    
    if (m_hToolbar) {
        SendMessage(m_hToolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
        
        // TODO: Add toolbar buttons
        TBBUTTON buttons[] = {
            // Add toolbar button definitions here
        };
        
        SendMessage(m_hToolbar, TB_ADDBUTTONS, 0, reinterpret_cast<LPARAM>(buttons));
        SendMessage(m_hToolbar, TB_AUTOSIZE, 0, 0);
    }
}

void MainWindow::CreateStatusBar() {
    m_hStatusBar = CreateWindowExW(
        0,
        STATUSCLASSNAMEW,
        nullptr,
        WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP,
        0, 0, 0, 0,
        m_hWnd,
        reinterpret_cast<HMENU>(IDC_STATUS_BAR),
        m_app->GetInstance(),
        nullptr
    );
    
    if (m_hStatusBar) {
        // Set status bar parts
        int parts[] = { 200, 400, -1 };
        SendMessage(m_hStatusBar, SB_SETPARTS, 3, reinterpret_cast<LPARAM>(parts));
        
        // Set initial text
        UpdateStatusBar(L"Ready");
    }
}

void MainWindow::LayoutChildWindows() {
    RECT clientRect;
    GetClientRect(m_hWnd, &clientRect);
    
    // Get toolbar and status bar heights
    int toolbarHeight = 0;
    int statusBarHeight = 0;
    
    if (m_hToolbar) {
        RECT toolbarRect;
        GetWindowRect(m_hToolbar, &toolbarRect);
        toolbarHeight = toolbarRect.bottom - toolbarRect.top;
    }
    
    if (m_hStatusBar) {
        RECT statusRect;
        GetWindowRect(m_hStatusBar, &statusRect);
        statusBarHeight = statusRect.bottom - statusRect.top;
    }
    
    int availableWidth = clientRect.right;
    int availableHeight = clientRect.bottom - toolbarHeight - statusBarHeight;
    
    // Define minimum sizes to prevent overlapping
    constexpr int MIN_TREE_WIDTH = 150;
    constexpr int MAX_TREE_WIDTH = 400;
    constexpr int MIN_OUTPUT_HEIGHT = 100;
    constexpr int MAX_OUTPUT_HEIGHT = 300;
    constexpr int MIN_EDITOR_WIDTH = 200;
    constexpr int MIN_EDITOR_HEIGHT = 150;
    constexpr int SPLITTER_SIZE = 4;
    
    // Use member variables for sizes, but apply constraints
    int treeWidth = std::min(MAX_TREE_WIDTH, std::max(MIN_TREE_WIDTH, m_treeWidth));
    int outputHeight = std::min(MAX_OUTPUT_HEIGHT, std::max(MIN_OUTPUT_HEIGHT, m_outputHeight));
    
    // Ensure minimum editor space is preserved
    if (availableWidth - treeWidth < MIN_EDITOR_WIDTH) {
        treeWidth = std::max(MIN_TREE_WIDTH, availableWidth - MIN_EDITOR_WIDTH);
    }
    
    if (availableHeight - outputHeight < MIN_EDITOR_HEIGHT) {
        outputHeight = std::max(MIN_OUTPUT_HEIGHT, availableHeight - MIN_EDITOR_HEIGHT);
    }
    
    // Calculate actual dimensions
    int editorWidth = availableWidth - treeWidth;
    int upperHeight = availableHeight - outputHeight;
    
    // Layout project tree (left panel) - only if there's enough space
    if (m_hProjectTree && treeWidth >= MIN_TREE_WIDTH && upperHeight > 0) {
        SetWindowPos(m_hProjectTree, nullptr,
                    0, toolbarHeight,
                    treeWidth, upperHeight,
                    SWP_NOZORDER | SWP_SHOWWINDOW);
    } else if (m_hProjectTree) {
        // Hide tree if not enough space
        ShowWindow(m_hProjectTree, SW_HIDE);
        treeWidth = 0;
        editorWidth = availableWidth;
    }
    
    // Layout editor (main area) - ensure it always has space
    if (m_hEditor && editorWidth > 0 && upperHeight > 0) {
        SetWindowPos(m_hEditor, nullptr,
                    treeWidth, toolbarHeight,
                    editorWidth, upperHeight,
                    SWP_NOZORDER | SWP_SHOWWINDOW);
    }
    
    // Layout output window (bottom panel) - only if there's enough space
    if (m_hOutputWindow && outputHeight >= MIN_OUTPUT_HEIGHT && availableHeight > MIN_EDITOR_HEIGHT) {
        SetWindowPos(m_hOutputWindow, nullptr,
                    0, toolbarHeight + upperHeight,
                    availableWidth, outputHeight,
                    SWP_NOZORDER | SWP_SHOWWINDOW);
    } else if (m_hOutputWindow) {
        // Hide output if not enough space
        ShowWindow(m_hOutputWindow, SW_HIDE);
    }
    
    // Force redraw to prevent display artifacts
    InvalidateRect(m_hWnd, nullptr, TRUE);
}

void MainWindow::UpdateTitle(const std::wstring& title) {
    std::wstring windowTitle = L"Native IDE";
    if (!title.empty()) {
        windowTitle += L" - " + title;
    }
    SetWindowTextW(m_hWnd, windowTitle.c_str());
}

void MainWindow::UpdateStatusBar(const std::wstring& text) {
    if (m_hStatusBar) {
        SendMessageW(m_hStatusBar, SB_SETTEXTW, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }
}

void MainWindow::RefreshProjectTree() {
    if (m_hProjectTree) {
        // TODO: Refresh project tree view
        TreeView_DeleteAllItems(m_hProjectTree);
        
        // Add project items
        // This would be implemented with actual project data
    }
}

void MainWindow::AppendOutput(const std::string& text) {
    if (m_hOutputWindow) {
        std::wstring wtext = IDEUtils::StringToWString(text);
        
        // Get current text length
        int length = GetWindowTextLength(m_hOutputWindow);
        
        // Move to end and append new text
        SendMessage(m_hOutputWindow, EM_SETSEL, length, length);
        SendMessageW(m_hOutputWindow, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(wtext.c_str()));
        
        // Scroll to bottom
        SendMessage(m_hOutputWindow, EM_SCROLLCARET, 0, 0);
    }
}

bool MainWindow::InitializeComponents() {
    // Initialize editor core
    m_editorCore = std::make_unique<NativeIDE::EditorCore>();
    if (!m_editorCore->Initialize()) {
        return false;
    }
    
    // Initialize project manager
    m_projectManager = std::make_unique<NativeIDE::ProjectManager>();
    m_projectManager->SetOnFileChanged([this](const std::wstring& eventType, const std::wstring& filePath) {
        HandleFileEvent(eventType, filePath);
    });
    
    // Initialize Git integration
    m_gitIntegration = std::make_unique<NativeIDE::GitIntegration>();
    m_gitIntegration->SetOnStatusChanged([this](const NativeIDE::GitStatus& status) {
        HandleGitStatusChanged(status);
    });
    
    // Initialize plugin manager
    m_pluginManager = std::make_unique<NativeIDE::PluginManager>();
    
    // Load plugins from plugins directory
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    std::wstring pluginsDir = std::filesystem::path(exePath).parent_path() / L"plugins";
    m_pluginManager->LoadPluginsFromDirectory(pluginsDir);
    
    return true;
}

void MainWindow::HandleFileEvent(const std::wstring& eventType, const std::wstring& filePath) {
    // Update project tree view
    RefreshProjectTree();
    
    // Notify plugins
    if (m_pluginManager) {
        if (eventType == L"added") {
            m_pluginManager->NotifyFileCreated(filePath);
        } else if (eventType == L"removed") {
            m_pluginManager->NotifyFileDeleted(filePath);
        } else if (eventType == L"changed") {
            m_pluginManager->NotifyFileModified(filePath);
        }
    }
    
    // Update status bar
    UpdateStatusBar(L"File " + eventType + L": " + std::filesystem::path(filePath).filename().wstring());
}

void MainWindow::HandleGitStatusChanged(const NativeIDE::GitStatus& status) {
    // Update window title with Git branch info
    std::wstring title = L"Native IDE";
    if (!status.branch.empty()) {
        title += L" [" + status.branch + L"]";
        if (!status.isClean) {
            title += L" *";
        }
    }
    UpdateTitle(title);
    
    // Update status bar with Git info
    std::wstring statusText;
    if (!status.branch.empty()) {
        statusText = L"Branch: " + status.branch;
        if (status.aheadBy > 0 || status.behindBy > 0) {
            statusText += L" (";
            if (status.aheadBy > 0) statusText += L"+" + std::to_wstring(status.aheadBy);
            if (status.behindBy > 0) statusText += L"-" + std::to_wstring(status.behindBy);
            statusText += L")";
        }
    }
    UpdateStatusBar(statusText);
    
    // Notify plugins
    if (m_pluginManager) {
        m_pluginManager->NotifyProjectChanged(m_projectManager->GetProjectPath());
    }
}

void MainWindow::ClearOutput() {
    if (m_hOutputWindow) {
        SetWindowTextW(m_hOutputWindow, L"");
    }
}

void MainWindow::OnMouseDown(WPARAM wParam, LPARAM lParam) {
    if (wParam & MK_LBUTTON) {
        int x = LOWORD(lParam);
        int y = HIWORD(lParam);
        
        RECT clientRect;
        GetClientRect(m_hWnd, &clientRect);
        
        int toolbarHeight = 0;
        if (m_hToolbar) {
            RECT toolbarRect;
            GetWindowRect(m_hToolbar, &toolbarRect);
            toolbarHeight = toolbarRect.bottom - toolbarRect.top;
        }
        
        int availableHeight = clientRect.bottom - toolbarHeight;
        
        // Check if clicking on vertical splitter (between tree and editor)
        if (x >= m_treeWidth - 2 && x <= m_treeWidth + 2 && y >= toolbarHeight && y <= toolbarHeight + availableHeight - m_outputHeight) {
            m_draggingVerticalSplitter = true;
            SetCapture(m_hWnd);
            m_lastMouseX = x;
            m_lastMouseY = y;
        }
        // Check if clicking on horizontal splitter (between editor/tree and output)
        else if (y >= toolbarHeight + availableHeight - m_outputHeight - 2 && 
                 y <= toolbarHeight + availableHeight - m_outputHeight + 2) {
            m_draggingHorizontalSplitter = true;
            SetCapture(m_hWnd);
            m_lastMouseX = x;
            m_lastMouseY = y;
        }
    }
}

void MainWindow::OnMouseUp(WPARAM wParam, LPARAM lParam) {
    if (m_draggingVerticalSplitter || m_draggingHorizontalSplitter) {
        m_draggingVerticalSplitter = false;
        m_draggingHorizontalSplitter = false;
        ReleaseCapture();
    }
}

void MainWindow::OnMouseMove(WPARAM wParam, LPARAM lParam) {
    int x = LOWORD(lParam);
    int y = HIWORD(lParam);
    
    if (m_draggingVerticalSplitter) {
        RECT clientRect;
        GetClientRect(m_hWnd, &clientRect);
        
        int deltaX = x - m_lastMouseX;
        int newTreeWidth = m_treeWidth + deltaX;
        
        // Apply constraints
        constexpr int MIN_TREE_WIDTH = 150;
        constexpr int MAX_TREE_WIDTH = 400;
        constexpr int MIN_EDITOR_WIDTH = 200;
        
        if (newTreeWidth >= MIN_TREE_WIDTH && 
            newTreeWidth <= MAX_TREE_WIDTH &&
            clientRect.right - newTreeWidth >= MIN_EDITOR_WIDTH) {
            
            m_treeWidth = newTreeWidth;
            LayoutChildWindows();
            m_lastMouseX = x;
        }
    }
    else if (m_draggingHorizontalSplitter) {
        RECT clientRect;
        GetClientRect(m_hWnd, &clientRect);
        
        int toolbarHeight = 0;
        if (m_hToolbar) {
            RECT toolbarRect;
            GetWindowRect(m_hToolbar, &toolbarRect);
            toolbarHeight = toolbarRect.bottom - toolbarRect.top;
        }
        
        int deltaY = m_lastMouseY - y;  // Inverted because we're measuring from bottom
        int newOutputHeight = m_outputHeight + deltaY;
        
        // Apply constraints
        constexpr int MIN_OUTPUT_HEIGHT = 100;
        constexpr int MAX_OUTPUT_HEIGHT = 300;
        constexpr int MIN_EDITOR_HEIGHT = 150;
        
        int availableHeight = clientRect.bottom - toolbarHeight;
        
        if (newOutputHeight >= MIN_OUTPUT_HEIGHT && 
            newOutputHeight <= MAX_OUTPUT_HEIGHT &&
            availableHeight - newOutputHeight >= MIN_EDITOR_HEIGHT) {
            
            m_outputHeight = newOutputHeight;
            LayoutChildWindows();
            m_lastMouseY = y;
        }
    }
}

bool MainWindow::OnSetCursor(LPARAM lParam) {
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(m_hWnd, &pt);
    
    RECT clientRect;
    GetClientRect(m_hWnd, &clientRect);
    
    int toolbarHeight = 0;
    if (m_hToolbar) {
        RECT toolbarRect;
        GetWindowRect(m_hToolbar, &toolbarRect);
        toolbarHeight = toolbarRect.bottom - toolbarRect.top;
    }
    
    int availableHeight = clientRect.bottom - toolbarHeight;
    
    // Check if over vertical splitter
    if (pt.x >= m_treeWidth - 2 && pt.x <= m_treeWidth + 2 && 
        pt.y >= toolbarHeight && pt.y <= toolbarHeight + availableHeight - m_outputHeight) {
        SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
        return true;
    }
    // Check if over horizontal splitter
    else if (pt.y >= toolbarHeight + availableHeight - m_outputHeight - 2 && 
             pt.y <= toolbarHeight + availableHeight - m_outputHeight + 2) {
        SetCursor(LoadCursor(nullptr, IDC_SIZENS));
        return true;
    }
    
    return false;
}

void MainWindow::AdaptLayoutToWindowSize() {
    RECT clientRect;
    GetClientRect(m_hWnd, &clientRect);
    
    int availableWidth = clientRect.right;
    int availableHeight = clientRect.bottom;
    
    // Get toolbar height
    int toolbarHeight = 0;
    if (m_hToolbar) {
        RECT toolbarRect;
        GetWindowRect(m_hToolbar, &toolbarRect);
        toolbarHeight = toolbarRect.bottom - toolbarRect.top;
    }
    
    availableHeight -= toolbarHeight;
    
    // Define responsive breakpoints
    constexpr int SMALL_WINDOW_WIDTH = 900;
    constexpr int MEDIUM_WINDOW_WIDTH = 1200;
    constexpr int SMALL_WINDOW_HEIGHT = 600;
    
    // Adapt tree width based on window width
    if (availableWidth < SMALL_WINDOW_WIDTH) {
        // Small window: reduce tree width or hide it
        if (availableWidth < 700) {
            m_treeWidth = 0; // Hide tree panel
        } else {
            m_treeWidth = std::max(120, availableWidth / 6); // Smaller tree
        }
    } else if (availableWidth < MEDIUM_WINDOW_WIDTH) {
        // Medium window: moderate tree width
        m_treeWidth = std::min(250, availableWidth / 5);
    } else {
        // Large window: standard or larger tree width
        m_treeWidth = std::min(300, availableWidth / 4);
    }
    
    // Adapt output height based on window height
    if (availableHeight < SMALL_WINDOW_HEIGHT) {
        // Small window: reduce output height
        m_outputHeight = std::max(80, availableHeight / 6);
    } else {
        // Normal window: standard output height
        m_outputHeight = std::min(200, availableHeight / 4);
    }
    
    // Apply constraints
    constexpr int MIN_TREE_WIDTH = 0;  // Allow hiding
    constexpr int MAX_TREE_WIDTH = 400;
    constexpr int MIN_OUTPUT_HEIGHT = 80;
    constexpr int MAX_OUTPUT_HEIGHT = 300;
    
    m_treeWidth = std::max(MIN_TREE_WIDTH, std::min(MAX_TREE_WIDTH, m_treeWidth));
    m_outputHeight = std::max(MIN_OUTPUT_HEIGHT, std::min(MAX_OUTPUT_HEIGHT, m_outputHeight));
    
    // Ensure minimum editor space
    constexpr int MIN_EDITOR_WIDTH = 200;
    constexpr int MIN_EDITOR_HEIGHT = 150;
    
    if (availableWidth - m_treeWidth < MIN_EDITOR_WIDTH) {
        m_treeWidth = std::max(0, availableWidth - MIN_EDITOR_WIDTH);
    }
    
    if (availableHeight - m_outputHeight < MIN_EDITOR_HEIGHT) {
        m_outputHeight = std::max(MIN_OUTPUT_HEIGHT, availableHeight - MIN_EDITOR_HEIGHT);
    }
}

void MainWindow::SaveLayoutSettings() {
    // Save current layout settings to registry or config file
    // This is a placeholder for persistence
    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\NativeIDE\\Layout", 0, nullptr,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
        
        DWORD treeWidth = static_cast<DWORD>(m_treeWidth);
        DWORD outputHeight = static_cast<DWORD>(m_outputHeight);
        
        RegSetValueExW(hKey, L"TreeWidth", 0, REG_DWORD, 
                      reinterpret_cast<const BYTE*>(&treeWidth), sizeof(DWORD));
        RegSetValueExW(hKey, L"OutputHeight", 0, REG_DWORD, 
                      reinterpret_cast<const BYTE*>(&outputHeight), sizeof(DWORD));
        
        RegCloseKey(hKey);
    }
}

void MainWindow::LoadLayoutSettings() {
    // Load layout settings from registry or config file
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\NativeIDE\\Layout", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        
        DWORD treeWidth = m_treeWidth;
        DWORD outputHeight = m_outputHeight;
        DWORD size = sizeof(DWORD);
        
        if (RegQueryValueExW(hKey, L"TreeWidth", nullptr, nullptr, 
                            reinterpret_cast<BYTE*>(&treeWidth), &size) == ERROR_SUCCESS) {
            m_treeWidth = static_cast<int>(treeWidth);
        }
        
        size = sizeof(DWORD);
        if (RegQueryValueExW(hKey, L"OutputHeight", nullptr, nullptr, 
                            reinterpret_cast<BYTE*>(&outputHeight), &size) == ERROR_SUCCESS) {
            m_outputHeight = static_cast<int>(outputHeight);
        }
        
        RegCloseKey(hKey);
    }
}

void MainWindow::CreateScintilla() {
    m_scintilla = CreateWindowEx(
        0, L"Scintilla", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL,
        0, 0, 0, 0, m_hWnd, (HMENU)IDC_SCINTILLA, GetModuleHandle(nullptr), nullptr
    );
}