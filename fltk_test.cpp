#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Button.H>

void button_callback(Fl_Widget* w, void*) {
    Fl_Button* b = (Fl_Button*)w;
    b->label("Clicked!");
}

int main(int argc, char** argv) {
    Fl_Window* window = new Fl_Window(340, 180);
    Fl_Button* button = new Fl_Button(120, 80, 100, 30, "Click Me");
    button->callback(button_callback);
    window->end();
    window->show(argc, argv);
    return Fl::run();
}
