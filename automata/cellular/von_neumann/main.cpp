#include <iostream>
#include <array>
#include <algorithm>
#include <vector>
#include <utility>
#include <sstream>
#include <fstream>
#include "raylib.h"

constexpr size_t WIDTH = 800;
constexpr size_t HEIGHT = 800;
constexpr size_t FIELD_WIDTH = 20;
constexpr size_t FIELD_HEIGHT = 20;
constexpr size_t WIN_WIDTH = WIDTH/FIELD_WIDTH;
constexpr size_t WIN_HEIGHT = HEIGHT/FIELD_HEIGHT;
constexpr size_t CELL_FIELD_WIDTH = WIN_WIDTH * 2;
constexpr size_t CELL_FIELD_HEIGHT = WIN_HEIGHT * 2;
constexpr size_t STATE_W = 8;
constexpr size_t STATE_H = 7;
constexpr float SELECT_MENU_W = 200;
constexpr float SELECT_MENU_H = 200;
const std::string PATH = "/Users/prazd/Desktop/books/cpp/cpp/automata/cellular/von_neumann/models/";

enum State: unsigned char {
        U, // base
        S, S0, S00, S01, S000, S1, S10, S11,
        C00, C10, C01, C11, 
        T00, T01, T02, T03,        // right/up/left/down
        T00A, T01A, T02A, T03A,    // active right/up/left/down
        T10, T11, T12, T13,        // special right/up/left/down
        T10A, T11A, T12A, T13A     // special  active right/up/left/down
};

constexpr std::string_view state_str[] = {
        "U", // base
        "S", "S0", "S00","S01", "S000", "S1", "S10", "S11",
        "C00", "C10", "C01", "C11",
        "T00", "T01", "T02", "T03",        // right/up/left/down
        "T00A", "T01A", "T02A", "T03A",    // active right/up/left/down
        "T10", "T11", "T12", "T13",        // special right/up/left/down
        "T10A", "T11A", "T12A", "T13A"     // special  active right/up/left/down
};


enum Direction: unsigned char {UP,DOWN,LEFT,RIGHT};

static constexpr State transit[] = {
   S, S0, S00, S01, S000, S1, S10, S11,
};

static constexpr State confluent[] = {
   C00, C10, C01, C11,
};


static constexpr State transport[] = {
    T00, T01, T02, T03,   // right/up/left/down
    T00A, T01A, T02A, T03A,   // right/up/left/down
    T10, T11, T12, T13,    // special right/up/left/down
    T10A, T11A, T12A, T13A    // special right/up/left/down
};

static constexpr State transport_normal[] = {
    T00, T01, T02, T03,         // right/up/left/down
};

static constexpr State transport_normal_active[] = {
    T00A, T01A, T02A, T03A,   // right/up/left/down
};

static constexpr State transport_special[] = {
    T10, T11, T12, T13,         // special right/up/left/down
};

static constexpr State transport_special_active[] = {
    T10A, T11A, T12A, T13A,    // special right/up/left/down
};


auto triangle_by_state(Direction d, float x_w, float y_w){
    float x3 = x_w/2;
    float y3 = y_w/4;
    float x2 = 0;
    float y2 = -y_w/4;
    float x1 = -x_w/2;
    float y1 = y_w/4;
    switch (d){
        // TODO: check
        case UP:     return std::tuple(Vector2{x3,y3}, Vector2{x2,y2}, Vector2{x1,y1});       //         {x,   y}
        case DOWN:   return std::tuple(Vector2{-x3,-y3}, Vector2{-x2,-y2}, Vector2{-x1,-y1}); // 180:    {-x, -y}
        case LEFT:   return std::tuple(Vector2{y3,-x3}, Vector2{y2,-x2}, Vector2{y1,-x1});    // 90:  {y,  -x}
        case RIGHT:  return std::tuple(Vector2{-y3, x3}, Vector2{-y2,x2}, Vector2{-y1, x1});   // 90:  {-y,  x}
    }
}

struct Automata {
    size_t win_i = 0;
    size_t win_j = 0;

    void update_win_pos(){
        if (IsKeyDown(KEY_LEFT)){
            if (win_j) --win_j;
        } else if (IsKeyDown(KEY_RIGHT)){
            if (((win_j + 1) + WIN_WIDTH) < CELL_FIELD_WIDTH) ++win_j;
        } else if (IsKeyDown(KEY_DOWN)){
            if (((win_i + 1) + WIN_HEIGHT) < CELL_FIELD_HEIGHT) ++win_i;
        } else if (IsKeyDown(KEY_UP)){
            if (win_i) --win_i;
        }
    }

    struct Cell {
       State state{};
       State get_state(){return state;}
       void set_state(State s){state = s;}
       State next_state = U;
       bool selected = false;

       // TODO: debug
       static State next(State current, State up, State down, State left, State right){
            bool is_signal = (down == T01A || down == T11A || up == T03A || up == T13A || 
                        left == T00A || left == T10A || right == T02A || right == T12A
                    );
            bool is_spec_signal = (down == T11A || up == T13A || left == T10A || right == T12A);  
            bool is_norm_signal = (down == T01A || up == T03A || left == T00A || right == T02A);
            bool is_inactive_norm_signal = (down == T01 || up == T03 || left == T00 || right == T02);
            auto is_active_confluent = [](State s){return (s == C01 || s == C11);};
            bool is_inactive_t_input = (left == T00 || down == T01 || right == T02 || up == T03);

            bool t_down_confluent_check =  (is_active_confluent(right) || is_active_confluent(up) || is_active_confluent(left));
            bool t_up_confluent_check =    (is_active_confluent(down) || is_active_confluent(right) || is_active_confluent(left));
            bool t_right_confluent_check = (is_active_confluent(down) || is_active_confluent(up) || is_active_confluent(left));
            bool t_left_confluent_check =  (is_active_confluent(down) || is_active_confluent(up) || is_active_confluent(right));
 
            switch (current) {
                case U:    return is_signal ? S : U;
                case S:    return is_signal ? S1  : S0;
                case S0:   return is_signal ? S01 : S00;
                case S00:  return is_signal ? T02 : S000;
                case S000: return is_signal ? T01 : T00;
                case S01:  return is_signal ? T10 : T03;
                case S1:   return is_signal ? S11 : S10;
                case S10:  return is_signal ? T12 : T11;
                case S11:  return is_signal ? C00 : T13;
            }
            if (std::any_of(std::begin(transport_normal), std::end(transport_normal), [current](auto el){return el == current;})){
                if (is_spec_signal) return U;
                if (current == T03 && t_down_confluent_check) return T03A;
                if (current == T01 && t_up_confluent_check) return T01A;
                if (current == T00 && t_right_confluent_check) return T00A;
                if (current == T02 && t_left_confluent_check) return T02A;
                return is_norm_signal ? (State)(current + 4): (State)(current);
            } else if (std::any_of(std::begin(transport_normal_active), std::end(transport_normal_active), [current](auto el){return el == current;})){
                if (is_spec_signal) return U;
                if (current == T03A && t_down_confluent_check) return T03A;
                if (current == T01A && t_up_confluent_check) return T01A;
                if (current == T00A && t_right_confluent_check) return T00A;
                if (current == T02A && t_left_confluent_check) return T02A;
                return is_norm_signal ? (State)(current): (State)(current-4);
            } else if (std::any_of(std::begin(transport_special), std::end(transport_special), [current](auto el){return el == current;})){
                if (is_norm_signal) return U;
                if (current == T13 && t_down_confluent_check) return  T13A;
                if (current == T11 && t_up_confluent_check) return  T11A;
                if (current == T10 && t_right_confluent_check) return  T10A;
                if (current == T12 && t_left_confluent_check) return T12A;
                return is_spec_signal ? (State)(current + 4): (State)(current);
            } else if (std::any_of(std::begin(transport_special_active), std::end(transport_special_active), [current](auto el){return el == current;})){
                if (is_norm_signal) return U;
                if (current == T13A && t_down_confluent_check) return T13A;
                if (current == T11A && t_up_confluent_check) return T11A;
                if (current == T10A && t_right_confluent_check) return T10A;
                if (current == T12A && t_left_confluent_check) return T12A;
                return is_spec_signal ? (State)(current): (State)(current-4);
            } else if (std::any_of(std::begin(confluent), std::end(confluent), [current](auto el){return el == current;})){
                if (is_spec_signal) return U;
                switch(current){
                    case C00: return (is_norm_signal && !is_inactive_t_input) ? C10 : C00;
                    case C01: return (is_norm_signal && !is_inactive_t_input) ? C10 : C00;
                    case C10: 
                    case C11: 
                        return (is_norm_signal && !is_inactive_t_input) ? C11 : C01;
                }
            }
            return current;
       }
    };
    Cell field[CELL_FIELD_HEIGHT * CELL_FIELD_WIDTH]{};

    void select_clear(){
        for (size_t i = 0; i != WIN_HEIGHT; ++i){
            for (size_t j = 0; j != WIN_WIDTH; ++j){
                auto pos = ((win_i + i) * CELL_FIELD_WIDTH) + (win_j + j);
                field[pos].selected = false;
            }
        } 
    }

    void next() {
        for (size_t i = 0; i < CELL_FIELD_HEIGHT; ++i){
            for (size_t j = 0; j < CELL_FIELD_WIDTH; ++j){
                auto &cell = field[(i * CELL_FIELD_WIDTH) + j];
                auto up_n = field[((((i + CELL_FIELD_HEIGHT - 1) % CELL_FIELD_HEIGHT) * CELL_FIELD_WIDTH) + j)].get_state();
                auto down_n = field[((((i + CELL_FIELD_HEIGHT + 1) % CELL_FIELD_HEIGHT) * CELL_FIELD_WIDTH) + j)].get_state();
                auto left_n = field[((i * CELL_FIELD_WIDTH) + ((j + CELL_FIELD_WIDTH - 1) % CELL_FIELD_WIDTH))].get_state();
                auto right_n = field[((i * CELL_FIELD_WIDTH) + ((j + CELL_FIELD_WIDTH + 1) % CELL_FIELD_WIDTH))].get_state();
                cell.next_state = Automata::Cell::next(cell.get_state(), up_n, down_n, left_n, right_n);
            }
        }

        for (size_t i = 0; i < CELL_FIELD_HEIGHT; ++i){
            for (size_t j = 0; j < CELL_FIELD_WIDTH; ++j){
                field[(i * CELL_FIELD_WIDTH) + j].set_state(field[(i * CELL_FIELD_WIDTH) + j].next_state);
            }
        }
    }
};

void draw_figure_by_state(State s, Rectangle rec, float offset){
    if (std::any_of(std::begin(transport), std::end(transport), [s](auto el){return el == s;})) {
    Direction d;
    Color c;
    switch(s){
        case T13: c = BLACK;   d = DOWN;  break;
        case T03: c = BLUE;    d = DOWN;  break;
        case T12: c = BLACK;   d = LEFT;  break;
        case T02: c = BLUE;    d = LEFT;  break;
        case T10: c = BLACK;   d = RIGHT; break;
        case T00: c = BLUE;    d = RIGHT; break;
        case T11: c = BLACK;   d = UP;    break;
        case T01: c = BLUE;    d = UP;    break;
        
        case T13A: c = PURPLE; d = DOWN;  break;
        case T03A: c = GREEN;  d = DOWN;  break;
        case T12A: c = PURPLE; d = LEFT;  break;
        case T02A: c = GREEN;  d = LEFT;  break;
        case T10A: c = PURPLE; d = RIGHT; break;
        case T00A: c = GREEN;  d = RIGHT; break;
        case T11A: c = PURPLE; d = UP;    break;
        case T01A: c = GREEN;  d = UP;    break;
    }
    
    auto [a3,a2,a1] = triangle_by_state(d, rec.width, rec.height);
    DrawTriangle({a3.x + rec.x + offset, a3.y + rec.y + offset}, {a2.x + rec.x + offset, a2.y + rec.y + offset}, {a1.x + rec.x + offset, a1.y + rec.y + offset}, c);
    } else if (std::any_of(std::begin(confluent), std::end(confluent), [s](auto el){return el == s;})){
        Color c;
        switch(s){
            case C00: c = BLUE;   break;
            case C01: c = RED;    break;
            case C10: c = GREEN;  break;
            case C11: c = PINK;   break;
        }
        DrawRectangle(rec.x + offset/2, rec.y + offset/2, rec.width/1.5f, rec.height/1.5f, c);
    } else if (std::any_of(std::begin(transit), std::end(transit), [s](auto el){return el == s;})){
        Color c;
        switch(s){
            case S:    c = BLACK;   break;
            case S0:   c = BLUE;    break;
            case S00:  c = GRAY;    break;
            case S01:  c = GREEN;   break;
            case S000: c = PINK;    break;
            case S1:   c = BROWN;   break;
            case S10:  c = RED;     break;
            case S11:  c = PURPLE;  break;
        }
        DrawCircle(rec.x + rec.width/2, rec.y + rec.height/2, rec.width/3.f, c);
    }

}

struct Input{
    Rectangle rec{0,0,100,20};
    std::stringstream ss;
    std::string s;
    void handle(){
        if (CheckCollisionPointRec(GetMousePosition(), rec)){
            if (IsKeyPressed(KEY_BACKSPACE)) s.pop_back();
            if (auto c = GetCharPressed(); c) 
                s += c;
        }
        ss << s;
        ss << " |";
        auto str = ss.str();
        DrawRectangleLinesEx(rec, 1.f, BLACK);
        DrawText(str.data(), rec.x, rec.y, 10.f, BLACK);
        ss.str("");
    }
};

ssize_t find_pos(Automata& a){
    for (size_t i = 0; i < WIN_HEIGHT; ++i){
        for (size_t j = 0; j < WIN_WIDTH; ++j){
            auto pos = ((a.win_i + i) * CELL_FIELD_WIDTH) + (a.win_j + j);
            auto r = Rectangle{float(j * FIELD_WIDTH), float(i * FIELD_HEIGHT), FIELD_WIDTH, FIELD_HEIGHT};
            if (CheckCollisionPointRec(GetMousePosition(), r)) return pos;
        }
    }
    return -1;
}

auto find_pos_ij(Automata& a){
    for (size_t i = 0; i < WIN_HEIGHT; ++i){
        for (size_t j = 0; j < WIN_WIDTH; ++j){
            auto r = Rectangle{float(j * FIELD_WIDTH), float(i * FIELD_HEIGHT), FIELD_WIDTH, FIELD_HEIGHT};
            if (CheckCollisionPointRec(GetMousePosition(), r)) return std::pair<size_t,size_t>{(a.win_i + i), (a.win_j + j)};
        }
    }
    return std::pair<size_t,size_t>{0,0};
}

template <typename Func>
struct InputMenu{

    Rectangle rec{0,0,200,200};
    Rectangle fill_button{0,0,20,20};
    Input input;
    Automata& a;
    ssize_t active_pos = 0;
    size_t active_pos_j = 0;
    size_t active_pos_i = 0;
    Func f;
    InputMenu(Automata& a, Func f): a(a), f(f){}
    bool active = false;

    void handle(KeyboardKey k){
        if (IsKeyPressed(k) && !CheckCollisionPointRec(GetMousePosition(), input.rec)){
            active = !active;
            if (active) {
                auto mouse = GetMousePosition();
                active_pos = find_pos(a);
                auto [pi,pj] = find_pos_ij(a);
                active_pos_i = pi;
                active_pos_j = pj;
                rec = Rectangle{mouse.x, mouse.y, 200, 200};
                input.rec = Rectangle{mouse.x+10, mouse.y+10, input.rec.width, input.rec.height};
                fill_button = Rectangle{mouse.x+input.rec.width + 10, mouse.y+10, fill_button.width, fill_button.height};
            }
        }
        if (!active) return;
        if (CheckCollisionPointRec(GetMousePosition(), fill_button) && IsMouseButtonPressed(0)){
            f(*this);
        }
        DrawRectangle(rec.x, rec.y, rec.width, rec.height, WHITE);
        DrawRectangle(fill_button.x, fill_button.y, fill_button.width, fill_button.height, GREEN);
        input.handle();
    }
};

struct SelectMenu {
    static constexpr float offset = 16;
    State state = U;
    bool active = false;
    Rectangle menu = {0,0,SELECT_MENU_W,SELECT_MENU_H};

    State arr[STATE_H][STATE_W]{
        {U},
        {S, S0, S00, S01, S000, S1, S10, S11},
        {C00, C10, C01, C11},
        {T00, T01, T02, T03},
        {T00A, T01A, T02A, T03A},
        {T10, T11, T12, T13},
        {T10A, T11A, T12A, T13A},
    };
    const char* arr_str[STATE_H][STATE_W]{
        {"U"},
        {"S", "S0", "S00", "S01", "S000", "S1", "S10", "S11"},
        {"C00", "C10", "C01", "C11"},
        {"T00", "T01", "T02", "T03"},
        {"T00A", "T01A", "T02A", "T03A"},
        {"T10", "T11", "T12", "T13"},
        {"T10A", "T11A", "T12A", "T13A"},
    };
    
    void draw(){
        if (IsKeyPressed(KEY_M)) {
            active = !active;
            if (active) {
                auto mouse = GetMousePosition();
                menu = Rectangle{mouse.x, mouse.y, menu.width, menu.height};
            }
        }
        if (!active) return;
        DrawRectangle(menu.x, menu.y, menu.width, menu.height, WHITE);
        float x = menu.x;
        float y = menu.y;
        float x_w = SELECT_MENU_W/STATE_W;
        float y_w = SELECT_MENU_H/STATE_H;
        Rectangle rec;
        for (size_t i = 0; i < STATE_H; ++i){
            for (size_t j = 0; j < STATE_W; ++j){
                rec = {x,y,x_w,y_w};
                if (CheckCollisionPointRec(GetMousePosition(), rec)){
                    if (IsMouseButtonPressed(0)) state = arr[i][j];
                    else DrawRectangleLinesEx(rec, 1.f, BLUE);
                } 
                if ((state == arr[i][j] && state == U && i == 0 && j == 0) || (state == arr[i][j] && state != U)) DrawRectangleLinesEx(rec, 1.f, GREEN);
                draw_figure_by_state(arr[i][j],{x, y, x_w, y_w}, offset);
                DrawText(arr_str[i][j], x, y, 10.f, BLACK);
                x += x_w;
            }
            x = menu.x;
            y += y_w;
        }
    }
};


struct StateMenu {
    Automata& a;
    size_t s_pos_i = 0;
    size_t s_pos_j = 0;
    bool select = false;
    StateMenu(Automata& a): a(a){}

    void handle(){
        if (IsKeyPressed(KEY_Q)){
            select = !select;
            if (select) {
                auto [i,j] = find_pos_ij(a);
                s_pos_i = i;
                s_pos_j = j;
            }
        }
        if (!select) {
            if (IsKeyPressed(KEY_C)) a.select_clear();
            return;
        }
        auto [e_pos_i, e_pos_j] = find_pos_ij(a);
        bool is_g_e = s_pos_i > e_pos_i;
        bool js_g_e = s_pos_j > e_pos_j;

        ssize_t idiff = is_g_e ?  s_pos_i - e_pos_i : e_pos_i - s_pos_i;
        ssize_t jdiff = js_g_e ?  s_pos_j - e_pos_j : e_pos_j - s_pos_j;
        ssize_t h = 0;
        a.select_clear();
        do {
            for (ssize_t i = 0; i != jdiff; ++i)
                a.field[((s_pos_i + (is_g_e ? -h : +h)) * CELL_FIELD_WIDTH) + (s_pos_j + (js_g_e ? -i : +i))].selected = true;
        } while(h++ != idiff);
    }
};

  void move_selected_area(auto& a){
        auto mouse_pos = find_pos(a);
        bool found_diff = 0;
        ssize_t diff = 0;
        std::vector<std::pair<size_t, State>> res;
        for (size_t i = 0; i < WIN_HEIGHT; ++i){
            for (size_t j = 0; j < WIN_WIDTH; ++j){
                auto pos = ((a.win_i + i) * CELL_FIELD_WIDTH) + (a.win_j + j);
                if (a.field[pos].selected){
                    if (!found_diff){
                        diff = ((ssize_t)mouse_pos-(ssize_t)pos);
                        found_diff = true;
                    }
                    res.push_back({pos+diff, a.field[pos].state});
                    a.field[pos].state = U;
                    a.field[pos].selected = false;
                }
            }
        }
        for (auto [pos, state]: res) {a.field[pos].state = state; a.field[pos].selected = true;}
    }

int main(){
    InitWindow(WIDTH, HEIGHT, "VNA");
    SelectMenu sm;
    Automata a;

    InputMenu im(a, [](auto& im){
        auto s = im.input.s;
        ssize_t pos = im.active_pos;
        if (pos == -1) return;
        for (auto el: s)
            im.a.field[pos--].set_state(el == '0' ? T00 : T00A);
    });

    InputMenu im_state_dump(a, [](auto& im){
        auto filename = PATH + im.input.s;
        std::ofstream f(filename);
        if (!f.is_open()) std::abort();
        size_t ki = 0;
        size_t kj = 0;
        bool s = false;
        for (size_t i = 0; i < WIN_HEIGHT; ++i){
            for (size_t j = 0; j < WIN_WIDTH; ++j){
                auto pos = ((im.a.win_i + i) * CELL_FIELD_WIDTH) + (im.a.win_j + j);
                if (im.a.field[pos].selected){
                    if (!s) s = true;
                    f << ki << '/' << kj << '/' << state_str[im.a.field[pos].get_state()] << '.';
                }
                if (s) ++kj;
            }
            if (s) {++ki; kj = 0; s = false;}
        }
    });

    InputMenu im_state_import(a, [](auto& im){
        auto filename = PATH + im.input.s;
        std::ifstream f(filename);
        if (!f.is_open()) std::abort();
        char c{};
        std::string s;
        size_t pos_i = 0;
        size_t pos_j = 0;
        size_t i = 0;
        while(f >> c){
            if (c == '/'){
                if (i == 0){
                    pos_i = std::atoi(s.data());
                    ++i;
                    s.clear();
                } else if (i == 1) {
                    pos_j = std::atoi(s.data());
                    ++i;
                    s.clear();
                }
            } else if (c == '.'){
                for (size_t k = 0, e = std::size(state_str); k != e; ++k){
                    if (s == state_str[k]) {
                        im.a.field[((im.active_pos_i + pos_i) * CELL_FIELD_WIDTH) + (im.active_pos_j + pos_j)].state = (State)k;
                        break;
                    }
                }
                i = 0;
                s.clear();
            } else {
                s+=c;
            }
        }
    });

    StateMenu state_menu(a);

    auto grid = []{
        RenderTexture2D result = LoadRenderTexture(WIDTH, HEIGHT);
        BeginTextureMode(result);
            ClearBackground(WHITE);
            for (size_t i = 0; i < HEIGHT; i+=FIELD_HEIGHT)
                DrawLine(0, i, WIDTH, i, BLACK);
            for (size_t i = 0; i < WIDTH; i+=FIELD_WIDTH)
                DrawLine(i, 0, i, HEIGHT, BLACK);
        EndTextureMode();
        return result;
    }();

    auto is_active = [&]{
        return (sm.active || im.active || im_state_dump.active || im_state_import.active);
    };

    bool move_selected = false;

    bool pressed = false;
    SetTargetFPS(60);
    while(!WindowShouldClose()){
        if (!is_active() && IsKeyPressed(KEY_P)) pressed = !pressed;
        BeginDrawing();
            ClearBackground(WHITE);
            DrawTextureRec(grid.texture, {0, 0, (float)grid.texture.width, -(float)grid.texture.height}, {0, 0}, WHITE);
            for (size_t i = 0; i < WIN_HEIGHT; ++i){
                for (size_t j = 0; j < WIN_WIDTH; ++j){
                    auto pos = ((a.win_i + i) * CELL_FIELD_WIDTH) + (a.win_j + j);
                    auto rec = Rectangle{float(j * FIELD_WIDTH), float(i * FIELD_HEIGHT), FIELD_WIDTH, FIELD_HEIGHT};
                    if (!is_active() && CheckCollisionPointRec(GetMousePosition(), rec) && (pressed ? IsMouseButtonPressed(0) : IsMouseButtonDown(0)))
                        a.field[pos].set_state(sm.state);
                    if (a.field[pos].selected) DrawRectangleLinesEx(rec, 1.f, RED);
                    draw_figure_by_state(a.field[pos].get_state(), rec, FIELD_WIDTH/2);
                }
            }
            if (!is_active() && IsKeyPressed(KEY_S))  a.next();
            if (!is_active() && IsKeyDown(KEY_N))  a.next();
            if (!(im.active || im_state_dump.active || im_state_import.active)) sm.draw();
            if (!(sm.active || im_state_dump.active || im_state_import.active)) im.handle(KEY_F);
            if (!(sm.active || im.active || im_state_import.active)) im_state_dump.handle(KEY_D);
            if (!(sm.active || im.active || im_state_dump.active)) im_state_import.handle(KEY_I);
            if (IsKeyPressed(KEY_Z)) move_selected = !move_selected;
            if (move_selected) move_selected_area(a);
            state_menu.handle();
            a.update_win_pos();
            DrawFPS(0,0);
        EndDrawing();
    }
    CloseWindow();
}