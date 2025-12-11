#define _WIN32_WINNT 0x0601  // Windows 7 or later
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

#include "RecipeDatabase.h"
#include "RecipeMatcher.h"

// --- GUI Constants ---
const int WIN_W = 950;
const int WIN_H = 700;

// --- Custom Modern Button ---
class ModernButton : public Fl_Button {
    Fl_Color hoverColor;
    Fl_Color normalColor;
    bool isHovered;

public:
    ModernButton(int x, int y, int w, int h, const char* l = 0) 
        : Fl_Button(x, y, w, h, l), isHovered(false) {
        box(FL_NO_BOX); // We draw it ourselves
        normalColor = fl_rgb_color(255, 105, 180); // Hot Pink
        hoverColor = fl_rgb_color(255, 182, 193);  // Light Pink
    }

    void setColors(Fl_Color normal, Fl_Color hover) {
        normalColor = normal;
        hoverColor = hover;
    }

    int handle(int event) override {
        switch (event) {
            case FL_ENTER:
                isHovered = true;
                redraw();
                return 1;
            case FL_LEAVE:
                isHovered = false;
                redraw();
                return 1;
        }
        return Fl_Button::handle(event);
    }

    void draw() override {
        fl_color(FL_WHITE);
        fl_rectf(x(), y(), w(), h());

        fl_color(fl_rgb_color(230, 230, 230));
        fl_pie(x() + 2, y() + 4, h(), h(), 0, 360);
        fl_pie(x() + w() - h() + 2, y() + 4, h(), h(), 0, 360);
        fl_rectf(x() + h()/2 + 2, y() + 4, w() - h(), h());

        if (value()) fl_color(fl_darker(normalColor)); 
        else if (isHovered) fl_color(hoverColor);
        else fl_color(normalColor);

        fl_pie(x(), y(), h(), h(), 0, 360);
        fl_pie(x() + w() - h(), y(), h(), h(), 0, 360);
        fl_rectf(x() + h()/2, y(), w() - h(), h());

        fl_color(FL_WHITE);
        fl_font(FL_HELVETICA_BOLD, 16);
        fl_draw(label(), x(), y(), w(), h(), FL_ALIGN_CENTER);
    }
};

// --- Custom Gradient Window ---
class GradientWindow : public Fl_Double_Window {
public:
    GradientWindow(int w, int h, const char* t) : Fl_Double_Window(w, h, t) {}

    void draw() override {
        for (int i = 0; i < h(); i++) {
            unsigned char r = 255;
            unsigned char g = 240 - (i * 48 / h());
            unsigned char b = 245 - (i * 42 / h());
            fl_color(fl_rgb_color(r, g, b));
            fl_line(0, i, w(), i);
        }
        Fl_Double_Window::draw(); 
    }
};

// --- Card Box for grouping ---
class CardBox : public Fl_Box {
public:
    CardBox(int x, int y, int w, int h, const char* l = 0) : Fl_Box(x, y, w, h, l) {}
    
    void draw() override {
        fl_color(fl_rgb_color(200, 180, 190)); 
        int r = 20; 
        fl_pie(x()+4, y()+4, r*2, r*2, 180, 270); 
        fl_pie(x()+w()-r*2+4, y()+4, r*2, r*2, 270, 360); 
        fl_pie(x()+w()-r*2+4, y()+h()-r*2+4, r*2, r*2, 0, 90); 
        fl_pie(x()+4, y()+h()-r*2+4, r*2, r*2, 90, 180); 
        fl_rectf(x()+r+4, y()+4, w()-2*r, h());
        fl_rectf(x()+4, y()+r+4, w(), h()-2*r);

        fl_color(FL_WHITE);
        fl_pie(x(), y(), r*2, r*2, 180, 270); 
        fl_pie(x()+w()-r*2, y(), r*2, r*2, 270, 360); 
        fl_pie(x()+w()-r*2, y()+h()-r*2, r*2, r*2, 0, 90); 
        fl_pie(x(), y()+h()-r*2, r*2, r*2, 90, 180); 
        fl_rectf(x()+r, y(), w()-2*r, h());
        fl_rectf(x(), y()+r, w(), h()-2*r);
        
        if (label()) {
            fl_color(fl_rgb_color(255, 105, 180)); 
            fl_font(FL_HELVETICA_BOLD, 20);
            fl_draw(label(), x() + 25, y() + 15, w(), 30, FL_ALIGN_LEFT);
            
            fl_line_style(FL_SOLID, 3);
            fl_line(x() + 25, y() + 45, x() + w() - 25, y() + 45);
            fl_line_style(0); 
        }
    }
};

// --- Custom Input Field ---
class ModernInput : public Fl_Input {
public:
    ModernInput(int x, int y, int w, int h, const char* l = 0) : Fl_Input(x, y, w, h, l) {
        box(FL_NO_BOX); 
        color(fl_rgb_color(250, 240, 245)); 
        selection_color(fl_rgb_color(255, 182, 193));
        textsize(18);
        textcolor(fl_rgb_color(50, 50, 50)); 
    }

    void draw() override {
        // 1. Draw background
        fl_color(color());
        fl_rectf(x(), y(), w(), h());

        // 2. Draw Border (Pink)
        fl_color(fl_rgb_color(255, 182, 193));
        fl_rect(x(), y(), w(), h());

        if (strlen(value()) == 0) {
            fl_color(fl_rgb_color(180, 180, 180));
            fl_font(textfont(), textsize());
            fl_draw("Enter ingredient...", x() + 5, y(), w()-10, h(), FL_ALIGN_LEFT);
        }

        Fl_Input::draw();
    }
};


class RecipeGUI : public GradientWindow {
private:
    RecipeDatabase db;
    std::vector<std::string> currentPantry;
    std::vector<MatchResult> currentResults;

    ModernInput* inputIngredient; 
    ModernButton* btnAdd;
    ModernButton* btnClear;
    Fl_Hold_Browser* browserPantry;
    
    ModernButton* btnFind;
    Fl_Hold_Browser* browserResults;
    
    Fl_Text_Display* displayDetails;
    Fl_Text_Buffer* bufferDetails;

public:
    RecipeGUI() : GradientWindow(WIN_W, WIN_H, "Smart Kitchen Assistant (Girly Edition)") {
        if (!db.loadFromFile("recipes.txt")) {
            fl_alert("Error: recipes.txt not found!");
        }

        // --- Header ---
        Fl_Box* header = new Fl_Box(0, 15, WIN_W, 60, "💖 Smart Kitchen Assistant 💖");
        header->labelcolor(fl_rgb_color(255, 255, 255));
        header->labelfont(FL_HELVETICA_BOLD);
        header->labelsize(36);

        // --- Left Card: Pantry ---
        int card1_x = 40;
        int card1_y = 90;
        int card1_w = 350;
        int card1_h = 550;

        CardBox* cardPantry = new CardBox(card1_x, card1_y, card1_w, card1_h, "My Pantry");
        
        inputIngredient = new ModernInput(card1_x + 25, card1_y + 60, 200, 40);
        
        btnAdd = new ModernButton(card1_x + 235, card1_y + 60, 90, 40, "Add 🌸");
        btnAdd->setColors(fl_rgb_color(255, 105, 180), fl_rgb_color(255, 160, 200)); 
        btnAdd->callback(cb_add, this);

        browserPantry = new Fl_Hold_Browser(card1_x + 25, card1_y + 120, card1_w - 50, 300);
        browserPantry->textsize(16);
        browserPantry->box(FL_FLAT_BOX);
        browserPantry->color(fl_rgb_color(255, 250, 250)); 
        browserPantry->selection_color(fl_rgb_color(255, 192, 203)); 
        
        btnClear = new ModernButton(card1_x + 25, card1_y + 440, card1_w - 50, 40, "Clear Pantry");
        btnClear->setColors(fl_rgb_color(200, 160, 180), fl_rgb_color(220, 180, 200)); 
        btnClear->callback(cb_clear, this);

        btnFind = new ModernButton(card1_x + 25, card1_y + 490, card1_w - 50, 45, "✨ Find Recipes ✨");
        btnFind->setColors(fl_rgb_color(147, 112, 219), fl_rgb_color(170, 140, 230)); 
        btnFind->callback(cb_find, this);


        // --- Right Card: Results ---
        int card2_x = 430;
        int card2_w = 480;

        CardBox* cardResults = new CardBox(card2_x, card1_y, card2_w, card1_h, "Matches & Details");

        browserResults = new Fl_Hold_Browser(card2_x + 25, card1_y + 60, card2_w - 50, 200);
        browserResults->textsize(16);
        browserResults->box(FL_FLAT_BOX);
        browserResults->color(fl_rgb_color(255, 250, 250));
        browserResults->selection_color(fl_rgb_color(255, 192, 203));
        browserResults->callback(cb_select_recipe, this);

        bufferDetails = new Fl_Text_Buffer();
        displayDetails = new Fl_Text_Display(card2_x + 25, card1_y + 280, card2_w - 50, 250);
        displayDetails->buffer(bufferDetails);
        displayDetails->textsize(16);
        displayDetails->box(FL_FLAT_BOX);
        displayDetails->color(fl_rgb_color(255, 255, 255)); 
        displayDetails->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);

        this->end();
        this->resizable(this);
        this->show();
    }

    // --- Callbacks ---
    static void cb_add(Fl_Widget* w, void* data) {
        RecipeGUI* gui = (RecipeGUI*)data;
        const char* val = gui->inputIngredient->value();
        if (val && strlen(val) > 0) {
            gui->currentPantry.push_back(val);
            gui->browserPantry->add(val);
            gui->inputIngredient->value("");
            gui->inputIngredient->take_focus();
        }
    }

    static void cb_clear(Fl_Widget* w, void* data) {
        RecipeGUI* gui = (RecipeGUI*)data;
        gui->currentPantry.clear();
        gui->browserPantry->clear();
        gui->browserResults->clear();
        gui->bufferDetails->text("");
    }

    static void cb_find(Fl_Widget* w, void* data) {
        RecipeGUI* gui = (RecipeGUI*)data;
        if (gui->currentPantry.empty()) {
            fl_alert("Please add at least one ingredient first.");
            return;
        }
        gui->currentResults = RecipeMatcher::findMatches(gui->db, gui->currentPantry);
        gui->browserResults->clear();
        gui->bufferDetails->text("");

        if (gui->currentResults.empty()) {
            gui->browserResults->add("No matches found.");
        } else {
            for (const auto& res : gui->currentResults) {
                std::string label = res.recipe->name + " (" + std::to_string((int)(res.matchPercentage * 100)) + "%)";
                gui->browserResults->add(label.c_str());
            }
            if (gui->browserResults->size() > 0) {
                gui->browserResults->select(1);
                gui->browserResults->do_callback();  // This will trigger the callback with the correct widget
            }
        }
    }

    static void cb_select_recipe(Fl_Widget* w, void* data) {
        RecipeGUI* gui = (RecipeGUI*)data;
        int index = gui->browserResults->value();
        std::cout << "Recipe selected: " << index << std::endl;
        
        if (index > 0 && index <= (int)gui->currentResults.size()) {
            const auto& match = gui->currentResults[index - 1];
            std::cout << "Recipe found: " << match.recipe->name << std::endl;
            
            std::string text = "RECIPE: " + match.recipe->name + "\n\n";
            text += "INGREDIENTS:\n";
            for(const auto& ing : match.recipe->ingredients) 
                text += " - " + ing + "\n";
            
            text += "\nINSTRUCTIONS:\n" + match.recipe->instructions + "\n\n";
            
            if (!match.missingIngredients.empty()) {
                text += "MISSING INGREDIENTS:\n";
                for(const auto& m : match.missingIngredients) 
                    text += " [x] " + m + "\n";
            } else {
                text += "[+] You have all ingredients!\n";
            }
            
            std::cout << "Setting text buffer with: " << text.length() << " characters" << std::endl;
            gui->bufferDetails->text(text.c_str());
            gui->displayDetails->redraw();
            Fl::check();
        } else {
            std::cerr << "Invalid recipe index: " << index << std::endl;
        }
    }
};

int main(int argc, char **argv) {
    // Initialize FLTK
    Fl::args(argc, argv);
    
    // Enable console for debugging
    if (AllocConsole()) {
        FILE* f;
        freopen_s(&f, "CONOUT$", "w", stdout);
        SetConsoleTitleA("Debug Console");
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