#include <windows.h>
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Box.H>
#include <FL/fl_draw.H>
#include <iostream>
#include <string>
#include <vector>

#include "RecipeDatabase.h"
#include "RecipeMatcher.h"

// --- GUI Constants ---
const int WIN_W = 950;
const int WIN_H = 700;

// ... (rest of the ModernButton, GradientWindow, CardBox, ModernInput, and RecipeGUI classes remain the same)

int main(int argc, char **argv) {
    // Initialize FLTK
    Fl::args(argc, argv);
    
    // Enable console for debugging
    if (AllocConsole()) {
        FILE* f;
        freopen_s(&f, "CONOUT$", "w", stdout);
        SetConsoleTitle(L"Debug Console");
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), 
                              FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    }
    
    std::cout << "Starting Smart Kitchen Assistant...\n";
    
    try {
        std::cout << "Creating GUI...\n";
        RecipeGUI gui;
        std::cout << "GUI created successfully. Starting event loop...\n";
        return Fl::run();
    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        MessageBoxA(NULL, e.what(), "Fatal Error", MB_ICONERROR | MB_OK);
        return 1;
    }
    catch (...) {
        std::cerr << "Unknown error occurred!\n";
        MessageBoxA(NULL, "An unknown error occurred while starting the application.", 
                   "Error", MB_ICONERROR | MB_OK);
        return 1;
    }
}
