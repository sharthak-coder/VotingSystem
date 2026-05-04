// ============================================================
//  Online Voting System — ASCII Terminal Interface (Fixed)
// ============================================================

#include "voting_system.h"
#include <limits>
#include <iomanip>
#include <iostream>
using namespace std;

#ifdef _WIN32
  #include <windows.h>
#endif

// ============================================================
//  ANSI COLORS (unchanged)
// ============================================================

#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"

#define BLACK   "\033[30m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"

#define BRED    "\033[91m"
#define BGREEN  "\033[92m"
#define BYELLOW "\033[93m"
#define BBLUE   "\033[94m"
#define BMAGENTA "\033[95m"
#define BCYAN   "\033[96m"
#define BWHITE  "\033[97m"

#define BG_BLUE    "\033[44m"
#define BG_GREEN   "\033[42m"
#define BG_RED     "\033[41m"
#define BG_YELLOW  "\033[43m"
#define BG_CYAN    "\033[46m"
#define BG_MAGENTA "\033[45m"
#define BG_BLACK   "\033[40m"

// ============================================================
//  BASIC HELPERS
// ============================================================

void enableColors() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= 0x0004;
    SetConsoleMode(hOut, dwMode);
#endif
}

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

string getInput(const string& prompt) {
    cout << "> " << prompt << " ";
    string input;
    getline(cin, input);
    return input;
}

int getMenuChoice(int min, int max) {
    while (true) {
        cout << "\nEnter choice [" << min << "-" << max << "]: ";
        string line;
        getline(cin, line);
        try {
            int c = stoi(line);
            if (c >= min && c <= max) return c;
        } catch (...) {}
        cout << "Invalid choice. Try again.\n";
    }
}

// ============================================================
//  ASCII BOX UI (FIXED)
// ============================================================

void printLine(int width = 60) {
    cout << "  +";
    for (int i = 0; i < width - 4; i++) cout << "-";
    cout << "+\n";
}

void printTopBorder(int width = 60) { printLine(width); }
void printBottomBorder(int width = 60) { printLine(width); }

void printRow(const string& text, int width = 60) {
    int inner = width - 6;
    cout << "  | " << left << setw(inner)
         << text.substr(0, inner) << " |\n";
}

void printCenteredRow(const string& text, int width = 60) {
    int inner = width - 6;
    int pad = max(0, (inner - (int)text.size()) / 2);
    string out = string(pad, ' ') + text;
    printRow(out, width);
}

// ============================================================
//  SIMPLE BANNER (SAFE)
// ============================================================

void printBanner() {
    clearScreen();
    cout << "\n";
    printTopBorder();
    printCenteredRow("ONLINE VOTING SYSTEM");
    printCenteredRow("Secure Terminal Interface");
    printBottomBorder();
    cout << "\n";
}

// ============================================================
//  MAIN APP (UNCHANGED LOGIC)
// ============================================================

class TerminalVotingApp {
private:
    VotingEngine engine;
    string userId, username, role;
    bool loggedIn = false;

    bool login() {
        printBanner();
        string u = getInput("Username:");
        string p = getInput("Password:");

        string res = engine.loginUser(u, p, role);

        if (res.find("\"success\":true") != string::npos) {
            username = u;
            loggedIn = true;
            cout << "\nLogin successful!\n";
            pauseScreen();
            return true;
        }
        cout << "\nLogin failed.\n";
        pauseScreen();
        return false;
    }

    void registerUser() {
        printBanner();
        string u = getInput("Username:");
        string p = getInput("Password:");

        string res = engine.registerVoter(u, p);

        if (res.find("\"success\":true") != string::npos)
            cout << "\nRegistered successfully!\n";
        else
            cout << "\nRegistration failed.\n";

        pauseScreen();
    }

    void authMenu() {
        while (!loggedIn) {
            printBanner();
            printRow("1. Login");
            printRow("2. Register");
            printRow("3. Exit");

            int c = getMenuChoice(1, 3);
            if (c == 1 && login()) return;
            if (c == 2) registerUser();
            if (c == 3) exit(0);
        }
    }

    void dashboard() {
        while (loggedIn) {
            printBanner();
            printRow("Welcome: " + username);
            printLine();
            printRow("1. View Elections");
            printRow("2. Vote");
            printRow("3. Results");
            printRow("4. Logout");

            int c = getMenuChoice(1, 4);
            if (c == 4) loggedIn = false;
        }
    }

public:
    void run() {
        enableColors();
        while (true) {
            authMenu();
            dashboard();
        }
    }
};

// ============================================================
//  MAIN
// ============================================================

int main() {
    TerminalVotingApp app;
    app.run();
    return 0;
}