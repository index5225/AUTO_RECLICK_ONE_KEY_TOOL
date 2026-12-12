#include <windows.h>
#include <stdio.h>
#include <stdbool.h>
#include <signal.h>
#include <string.h>
#include <ctype.h>

#define DEFAULT_TARGET_TITLE "FNaFIntoThePit"
#define DEFAULT_KEY 'E'

volatile bool keep_running = true;

void handle_sigint(int sig) {
    printf("\n[!] Signal detected: Shutting down and Exit...\n");
    keep_running = false;
}

void HardPressKey(WORD wVk, int holdTime) {
    INPUT input = {0};

    UINT scanCode = MapVirtualKey(wVk, MAPVK_VK_TO_VSC);

    input.type = INPUT_KEYBOARD;
    input.ki.wVk = wVk;
    input.ki.wScan = scanCode;
    input.ki.dwFlags = KEYEVENTF_SCANCODE;
    SendInput(1, &input, sizeof(INPUT));

    Sleep(holdTime);

    input.ki.dwFlags = KEYEVENTF_SCANCODE | KEYEVENTF_KEYUP;
    SendInput(1, &input, sizeof(INPUT));
}

static void trim_newline(char *str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

// Converts user input to a virtual key code; returns 0 if it cannot be recognized.
static WORD parse_key_input(const char *input) {
    if (input == NULL || input[0] == '\0') {
        return DEFAULT_KEY;
    }

    // Single character (English letter or number)
    if (strlen(input) == 1) {
        unsigned char ch = (unsigned char)input[0];
        if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) {
            return (WORD)toupper(ch);
        }
        if (ch >= '0' && ch <= '9') {
            return (WORD)ch;
        }
    }

    // Common Special Key Names (Case-Insensitive)
    if (_stricmp(input, "SPACE") == 0) return VK_SPACE;
    if (_stricmp(input, "ENTER") == 0) return VK_RETURN;
    if (_stricmp(input, "ESC") == 0 || _stricmp(input, "ESCAPE") == 0) return VK_ESCAPE;
    if (_stricmp(input, "TAB") == 0) return VK_TAB;
    if (_stricmp(input, "SHIFT") == 0) return VK_SHIFT;
    if (_stricmp(input, "CTRL") == 0 || _stricmp(input, "CONTROL") == 0) return VK_CONTROL;
    if (_stricmp(input, "ALT") == 0) return VK_MENU;
    if (_stricmp(input, "UP") == 0) return VK_UP;
    if (_stricmp(input, "DOWN") == 0) return VK_DOWN;
    if (_stricmp(input, "LEFT") == 0) return VK_LEFT;
    if (_stricmp(input, "RIGHT") == 0) return VK_RIGHT;

    for (int i = 1; i <= 12; i++) {
        char f_name[8];
        snprintf(f_name, sizeof(f_name), "F%d", i);
        if (_stricmp(input, f_name) == 0) {
            return (WORD)(VK_F1 + (i - 1));
        }
    }

    return 0;
}

// Read and update target window and rapid-fire key settings
static void configure_settings(char *target_title, size_t title_size, WORD *target_key) {
    char input_buf[256];

    // Each reset reverts to the default value, allowing the user to press Enter to keep it or enter a new value.
    strncpy(target_title, DEFAULT_TARGET_TITLE, title_size - 1);
    target_title[title_size - 1] = '\0';
    *target_key = DEFAULT_KEY;

    // 1. Enter the target window name
    printf("\nEnter target window title (press Enter for default [%s]): ", DEFAULT_TARGET_TITLE);
    fflush(stdout);
    if (fgets(input_buf, sizeof(input_buf), stdin) != NULL) {
        trim_newline(input_buf);
        if (input_buf[0] != '\0') {
            strncpy(target_title, input_buf, title_size - 1);
            target_title[title_size - 1] = '\0';
        }
    }

    // 2. Enter Custom Key
    printf("Enter key to spam [A-Z, 0-9, SPACE, ENTER, F1-F12] (default [%c]): ", DEFAULT_KEY);
    fflush(stdout);
    while (fgets(input_buf, sizeof(input_buf), stdin) != NULL) {
        trim_newline(input_buf);
        WORD parsed = parse_key_input(input_buf);
        if (parsed != 0) {
            *target_key = parsed;
            break;
        }
        printf("Invalid key. Try again [A-Z, 0-9, SPACE, ENTER, F1-F12] (default [%c]): ", DEFAULT_KEY);
        fflush(stdout);
    }

    printf("\nTarget Window: %s\n", target_title);
    printf("Target Key VK: 0x%02X\n", *target_key);
    printf("Controls: [F1] Start/Pause, [Ctrl+F2] Re-enter Settings, [Ctrl+C] Close\n");
    printf("==========================================\n");
    fflush(stdout);
}

int main() {
    signal(SIGINT, handle_sigint);

    char target_title[256] = DEFAULT_TARGET_TITLE;
    WORD target_key = DEFAULT_KEY;

    bool clicking = false;
    bool key_pressed = false;
    bool combo_pressed = false;
    char title[256];

    printf("==========================================\n");
    printf("Welcome to use AUTO_RECLICKER\n");
    printf("!!! Please ensure that you run this program with Administrator privileges !!!\n");
    printf("==========================================\n");

    configure_settings(target_title, sizeof(target_title), &target_key);

    while (keep_running) {
        // Detect Ctrl + F2 to Re-enter Settings
        bool ctrl_down = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        bool f2_down = (GetAsyncKeyState(VK_F2) & 0x8000) != 0;

        if (ctrl_down && f2_down) {
            if (!combo_pressed) {
                combo_pressed = true;
                clicking = false;
                key_pressed = false;
                printf("\n>> [Ctrl+F2] Reconfiguring settings (Paused)...\n");
                Beep(600, 120);
                configure_settings(target_title, sizeof(target_title), &target_key);
            }
        } else if (!f2_down) {
            combo_pressed = false;
        }

        // Detect F1 Toggle
        if (GetAsyncKeyState(VK_F1) & 0x8000) {
            if (!key_pressed) {
                clicking = !clicking;
                key_pressed = true;
                printf(">> Current Status: %s\n", clicking ? "Rapid-clicking" : "Paused");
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
                if (strstr(title, target_title) != NULL) {
                    HardPressKey(target_key, 10);
                }
            }
        }

        Sleep(33);
    }

    printf("Program Exited Safely\n");
    return 0;
}
