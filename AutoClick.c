#include <windows.h>
#include <stdio.h>
#include <stdbool.h>
#include <signal.h>

volatile bool keep_running = true;

// 信號處理：Ctrl+C 優雅退出
void handle_sigint(int sig) {
    printf("\n[!] 偵測到信號，正在關閉生產線...\n");
    keep_running = false;
}

// 進階版按鍵模擬：支援硬體掃描碼 (Scan Code)
void HardPressKey(WORD wVk, int holdTime) {
    INPUT input = {0};
    
    // 取得硬體掃描碼
    UINT scanCode = MapVirtualKey(wVk, MAPVK_VK_TO_VSC);

    // 1. 模擬按下
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = wVk;
    input.ki.wScan = scanCode;
    input.ki.dwFlags = KEYEVENTF_SCANCODE; 
    SendInput(1, &input, sizeof(INPUT));

    // 2. 短暫持有按鍵 (讓遊戲引擎有時間偵測到按壓)
    Sleep(holdTime);

    // 3. 模擬放開
    input.ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(INPUT));
}

int main() {
    signal(SIGINT, handle_sigint);
    
    bool clicking = false;
    bool key_pressed = false;
    char title[256];

    printf("==========================================\n");
    printf("   ITTP Engineering Clicker v3.0 (ScanCode)\n");
    printf("==========================================\n");
    printf("目標視窗: FNaFIntoThePit\n");
    printf("控制鍵: [F1] 啟動/暫停, [Ctrl+C] 關閉\n");
    printf("!!! 請確保以「管理員權限」執行此程式 !!!\n");
    printf("------------------------------------------\n");
    fflush(stdout);

    while (keep_running) {
        // 偵測 F1 切換
        if (GetAsyncKeyState(VK_F1) & 0x8000) {
            if (!key_pressed) {
                clicking = !clicking;
                key_pressed = true;
                printf(">> 目前狀態: %s\n", clicking ? "正在連點" : "已暫停");
                fflush(stdout);
                Beep(clicking ? 900 : 450, 150);
            }
        } else {
            key_pressed = false;
        }

        if (clicking) {
            HWND hwnd = GetForegroundWindow();
            if (hwnd) {
                GetWindowText(hwnd, title, sizeof(title));
                
                // 標題檢查 (支援你截圖中的名稱)
                if (strstr(title, "FNaFIntoThePit")) {
                    // 執行硬體級連點，設定 10ms 的按壓持續時間
                    HardPressKey(0x45, 10); 
                }
            }
        }
        
        // 總循環延遲，控制在約 30Hz
        Sleep(33);
    }

    printf("程序安全退出。\n");
    return 0;
}