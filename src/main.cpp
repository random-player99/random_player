#include <iostream>
#include "raylib.h"
#include <deque>
#include <raymath.h>
#include <fstream>
#include <algorithm>
#include <vector>
#include <unordered_set>


using namespace std;

Color green = {173, 204, 96, 255};
Color darkGreen = {43, 51, 24, 255};

int cellSize = 30;
int cellCount = 25;
int offset = 75;

bool soundEnabled = true;

vector<int> highScoreList;
bool showHighScore = false;

double lastUpdateTime = 0;

struct vector2hash{
    size_t operator()(const Vector2& v) const{
        return hash<float>()(v.x) xor (hash<float>()(v.y) << 1);
    }
};


enum GameState {
    STATE_MENU,
    STATE_GAMEPLAY,
    STATE_PAUSED,
    STATE_HIGHSCORE,
    STATE_OPTIONS,
};

GameState currentState = STATE_MENU;

enum GameMode{
    MODE_CLASSIC,
    MODE_NO_WALL,
};

GameMode currentMode = MODE_CLASSIC;

enum Difficulty{
    DIFF_EASY,
    DIFF_NORMAL,
    DIFF_HARD,
};

Difficulty currentDiff = DIFF_NORMAL;
double snakeSpeed = 0.15;

void LoadHighScore(){
    highScoreList.clear();
    ifstream file("highscore.txt");
    if(file.is_open()){
        int val;
        while(file >> val){
            highScoreList.push_back(val);
        }
        file.close();
    }

    while(highScoreList.size() < 5){
        highScoreList.push_back(0);
    }

    sort(highScoreList.begin(), highScoreList.end(), greater<int>());
}

void SaveHighScore(){
    ofstream file("highscore.txt");
    if(file.is_open()){
        for(size_t i = 0; i < 5 and i < highScoreList.size(); ++i){
            file << highScoreList[i] << '\n';
        }
        file.close();
    }
}

void SaveSettings(){
    ofstream file("settings.txt");
    if(file.is_open()){
        file << soundEnabled << '\n';
        file << (int)currentMode << '\n';
        file << (int)currentDiff << '\n';
        file << snakeSpeed << '\n';
        
        file.close();
    }
}

void LoadSettings(){
    ifstream file("settings.txt");
    if(file.is_open()){
        int modeInt, diffInt;
        file >> soundEnabled;
        file >> modeInt;
        file >> diffInt;
        file >> snakeSpeed;
        
        currentMode = (GameMode)modeInt;
        currentDiff = (Difficulty)diffInt;

        file.close();
    }
}

bool DrawButton(Rectangle rect, const char* text, int fontSize, Color baseColor, Color hoverColor, Color textColor) {
    Vector2 mousePos = GetMousePosition();
    bool hovered = CheckCollisionPointRec(mousePos, rect);
    
    // Draw button background (change color if hovered)
    DrawRectangleRounded(rect, 0.3f, 4, hovered ? hoverColor : baseColor);
    DrawRectangleRoundedLinesEx(rect, 0.3f, 4, 3, darkGreen); // Border
    
    // Center the text inside the button
    int textWidth = MeasureText(text, fontSize);
    int textX = rect.x + (rect.width - textWidth) / 2;
    int textY = rect.y + (rect.height - fontSize) / 2;
    
    DrawText(text, textX, textY, fontSize, textColor);
    
    // Return true only if clicked
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

bool elementInDeque(Vector2 element, deque<Vector2> deque){
    for(unsigned int i = 0; i < deque.size(); ++i){
        if(Vector2Equals(element, deque[i])){
            return true;
        }
    }
    return false; 
};

bool eventTriggered(double interval){
    double currTime = GetTime();
    if(currTime - lastUpdateTime >= interval){
        lastUpdateTime = currTime;
        return true;
    }
    return false;
}

class Food{
    public:
        Vector2 position;
        Texture2D texture;

        Vector2 getRandomCell(){
            float x = GetRandomValue(0, 24);
            float y = GetRandomValue(0, 24);
            return Vector2 {x, y};
        }

        Vector2 getRandomPos(deque<Vector2> snakeBody){
            
            unordered_set<Vector2, vector2hash> snakeLookup;
            for(const auto& segment : snakeBody){
                snakeLookup.insert(segment);
            }
            Vector2 position = getRandomCell();
            while(snakeLookup.find(position) != snakeLookup.end()){
                position = getRandomCell();
            }
            return position;
        }

        Food(deque<Vector2> snakeBody){
            Image image = LoadImage("food.png");
            texture = LoadTextureFromImage(image);
            UnloadImage(image);
            position = getRandomPos(snakeBody);

        }
        ~Food(){
            UnloadTexture(texture);
        }
        

    void draw(){
        
        DrawTexture(texture, offset + position.x*cellSize, offset + position.y*cellSize, WHITE);
    }
};

class Snake{
public:
    deque<Vector2> body = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
    Vector2 direction = {1, 0};
    Vector2 lastMovingDirection = {1, 0};
    bool addSegment = false;
    
    void draw(){
        for(unsigned i = 0; i< body.size(); ++i){
            float x = body[i].x;
            float y = body[i].y;

            Rectangle segment = Rectangle{offset + x*cellSize,  offset + y*cellSize, (float)cellSize, (float)cellSize};

            DrawRectangleRounded(segment, 0.5, 6, darkGreen);
        }
    }

    void update(){
        lastMovingDirection = direction;
        body.push_front(Vector2Add(body[0], direction));
        if(addSegment == true){
            addSegment = false;
        }
        else{
            body.pop_back();
        }
    }

};

class Game{
public:
    Snake snake;
    Food food{snake.body};
    bool running = true;
    int score = 0;
    Sound eatSound;
    Sound hitWallSound;

    Game(){
        InitAudioDevice();
        eatSound = LoadSound("eat.mp3");
        hitWallSound = LoadSound("wall.mp3");
    }

    ~Game(){
        UnloadSound(eatSound);
        UnloadSound(hitWallSound);
        CloseAudioDevice();
    }

    void draw(){
        if(running){
            snake.draw();
            food.draw();
        }
        else{
            int gameOverWidth = MeasureText("GAME OVER", 40);
            int restartWidth = MeasureText("Press ENTER to play again", 20);

            int gameOver_x = GetScreenWidth()/2 - gameOverWidth/2;
            int restart_x = GetScreenWidth()/2 - restartWidth/2;

            DrawText("GAME OVER", gameOver_x, GetScreenHeight()/2 - 20, 40, darkGreen);
            DrawText("Press ENTER to play again", restart_x, GetScreenHeight()/2 + 30, 20, darkGreen);
        }
        
    }

    void update(){
        if(running){
            snake.update();
            checkCollisionWithFood();
            checkCollisionWithEdges();
            checkCollisionWithTail();
        }
        
    }

    void checkCollisionWithFood(){
        if(Vector2Equals(snake.body[0], food.position)){
            ++score;
            food.position = food.getRandomPos(snake.body);
            snake.addSegment = true;
            if(soundEnabled){
                PlaySound(eatSound);
            }
        }
    }

    void checkCollisionWithEdges(){
        if(currentMode == MODE_CLASSIC){
            if(snake.body[0].x == cellCount or snake.body[0].x == -1){
                GameOver();
            }
            if(snake.body[0].y == cellCount or snake.body[0].y == -1){
                GameOver();
            }
        }
        
        else if(currentMode == MODE_NO_WALL){
            if(snake.body[0].x >= cellCount){
                snake.body[0].x = 0;
            }
            else if(snake.body[0].x < 0){
                snake.body[0].x = cellCount - 1;
            }
            
            if(snake.body[0].y >= cellCount){
                snake.body[0].y = 0;
            }
            else if(snake.body[0].y < 0){
                snake.body[0].y = cellCount - 1;
            }
        }
    }

    void checkCollisionWithTail(){
        deque<Vector2> headlessBody = snake.body;
        headlessBody.pop_front();

        if(elementInDeque(snake.body[0], headlessBody)){
            GameOver();
        }
    }

    void GameOver(){
        running = false;
        if(soundEnabled){
        PlaySound(hitWallSound);
        }

        highScoreList.push_back(score);
        sort(highScoreList.begin(), highScoreList.end(), greater<int>());

        if(highScoreList.size() > 5){
            highScoreList.resize(5);
        }

        SaveHighScore();
    }

    void Reset(){
        snake.body = {Vector2{6, 9}, Vector2{5, 9}, Vector2{4, 9}};
        snake.direction = {1, 0};
        snake.lastMovingDirection = {1, 0};
        food.position = food.getRandomPos(snake.body);
        score = 0;
        running = true;
    }
    
    void SaveGame(){
        ofstream saveFile("savegame.txt");
        if(saveFile.is_open()){
            saveFile << score << '\n';
            saveFile << snake.direction.x << " " << snake.direction.y << '\n';
            saveFile << snake.lastMovingDirection.x << " " << snake.lastMovingDirection.y << '\n';
            saveFile << food.position.x << " " << food.position.y << '\n';

            saveFile << snake.body.size() << '\n';
            for(const auto& segment : snake.body){
                saveFile << segment.x << " " << segment.y << '\n';
            }

            saveFile.close();
        }
    }

    bool LoadGame(){
        ifstream loadFile("savegame.txt");
        if(!loadFile.is_open()){
            return false; // check if save file exits or not
        }

        //load variables
        loadFile >> score;
        loadFile >> snake.direction.x >> snake.direction.y;
        loadFile >> snake.lastMovingDirection.x >> snake.lastMovingDirection.y;
        loadFile >> food.position.x >> food.position.y;

        size_t bodySize;
        loadFile >> bodySize;

        snake.body.clear();

        for(size_t i = 0; i < bodySize; ++i){
            Vector2 segment;
            loadFile >> segment.x >> segment.y;
            snake.body.push_back(segment);
            
        }

        loadFile.close();
        running = true;
        return true;
    }
};



int main(){

    InitWindow(2*offset + cellSize*cellCount, 2*offset + cellSize*cellCount, "Snake game");
    SetTargetFPS(60);
    
    SetExitKey(KEY_NULL);

    Game game;

    //define buttons
    float windowWidth = 2 * offset + cellSize * cellCount;
    float btnWidth = 220;
    float btnHeight = 55;
    float btnX = (windowWidth - btnWidth) / 2;
    float pauseBtnSize = 40;

    //menu 
    Rectangle newGameBtn = {btnX, 220, btnWidth, btnHeight};
    Rectangle loadGameBtn = {btnX, 285, btnWidth, btnHeight};
    Rectangle highScoreBtn = {btnX, 350, btnWidth, btnHeight};
    Rectangle optionsBtn = { btnX, 415, btnWidth, btnHeight };

    //options
    Rectangle soundToggleBtn = { btnX, 230, btnWidth, btnHeight };
    Rectangle gameModeBtn = {btnX, 295, btnWidth, btnHeight};
    Rectangle diffBtn = {btnX, 360, btnWidth, btnHeight};

    //others
    Rectangle backBtn = { btnX, (float)offset+cellSize*cellCount-btnHeight-40, btnWidth, btnHeight };

    //in game
    Rectangle pauseBtn = {(float)offset+cellSize*cellCount-pauseBtnSize, (float)offset-5-pauseBtnSize-10, 40, 40};

    // keep track of whether save file was missing when they try to load
    bool showLoadError = false;
    float errorTimer = 0;

    LoadHighScore();
    LoadSettings();

    while(WindowShouldClose() == false){

        switch(currentState){
            case STATE_MENU:{
                break;
            }

            case STATE_GAMEPLAY:{
                if(game.running){
                    if(eventTriggered(snakeSpeed)){
                        game.update();
                    }

                    if(IsKeyPressed(KEY_UP) and game.snake.lastMovingDirection.y != 1){
                        game.snake.direction = {0, -1};
                    }

                    if(IsKeyPressed(KEY_DOWN) and game.snake.lastMovingDirection.y != -1){
                        game.snake.direction = {0, 1};
                    }

                    if(IsKeyPressed(KEY_RIGHT) and game.snake.lastMovingDirection.x != -1){
                        game.snake.direction = {1, 0};
                    }

                    if(IsKeyPressed(KEY_LEFT) and game.snake.lastMovingDirection.x != 1){
                        game.snake.direction = {-1, 0};
                    }
                }
                else{
                    if(IsKeyPressed(KEY_ENTER)){
                        game.Reset();
                    }

                    if(IsKeyPressed(KEY_ESCAPE)){
                        currentState = STATE_MENU;
                        game.Reset();
                    }
                }
                break;
            }

            case STATE_PAUSED:{
                    
                if (IsKeyPressed(KEY_ENTER)) {
                    currentState = STATE_GAMEPLAY;
                }
                if (IsKeyPressed(KEY_ESCAPE)) {
                    
                    currentState = STATE_MENU;
                    game.running = false;
                }
                break;
            }

            case STATE_HIGHSCORE:{
                if(IsKeyPressed(KEY_ESCAPE)){
                    currentState = STATE_MENU;
                }
                break;
            }

            case STATE_OPTIONS:{

                break;
            }
        }

        
        
        //drawing

        BeginDrawing();
        ClearBackground(green);

        DrawRectangleLinesEx(Rectangle{(float)offset-5, (float)offset-5, (float)cellCount*cellSize +10, (float)cellCount*cellSize +10}, 5, darkGreen);
        DrawText("SNAKE GAME", offset-5, offset-45, 40, darkGreen);

        if (currentState == STATE_GAMEPLAY or currentState == STATE_PAUSED) {
        
            if (DrawButton(pauseBtn, "||", 20, darkGreen, green, WHITE)) {
                if (currentState == STATE_GAMEPLAY) {
                    game.SaveGame();
                    currentState = STATE_PAUSED;
                } else {
                    currentState = STATE_GAMEPLAY;
                }
            }
        }

        switch(currentState){
            case STATE_MENU:{
                if (DrawButton(newGameBtn, "NEW GAME", 22, darkGreen, green, WHITE)) {
                    game.Reset();
                    currentState = STATE_GAMEPLAY;
                    showLoadError = false;
                }
                
                if(DrawButton(loadGameBtn, "LOAD GAME", 22, darkGreen, green, WHITE)){
                    if(game.LoadGame()){
                        currentState = STATE_GAMEPLAY;
                        showLoadError = false;

                    }
                    else{
                        showLoadError = true;
                        errorTimer = GetTime();
                    }
                }

                if(DrawButton(highScoreBtn, "HIGH SCORE", 22, darkGreen, green, WHITE)){
                    currentState = STATE_HIGHSCORE;
                }
                
                if (DrawButton(optionsBtn, "OPTIONS", 22, darkGreen, green, WHITE)) {
                    currentState = STATE_OPTIONS;
                }

                if(showLoadError){
                    if(GetTime()-errorTimer <= 2.0f){
                        int errorWidth = MeasureText("No save file found", 20);
                        DrawText("No save file found", (windowWidth-errorWidth)/2, 190, 20, MAROON);
                    }
                    else{
                        showLoadError = false;
                    }
                }
                break;
            }

            case STATE_GAMEPLAY:{
                DrawText("SCORE: ", offset-5, offset+cellSize*cellCount+10, 40, darkGreen);
                int scoreWidth = MeasureText("SCORE: ", 40);
                DrawText(TextFormat("%i", game.score), offset-5+scoreWidth, offset+cellSize*cellCount+10, 40, darkGreen);
                game.draw();
                break;
            }

            case STATE_PAUSED:{
                DrawText("SCORE: ", offset-5, offset+cellSize*cellCount+10, 40, darkGreen);
                int scoreW = MeasureText("SCORE: ", 40);
                DrawText(TextFormat("%i", game.score), offset-5+scoreW, offset+cellSize*cellCount+10, 40, darkGreen);
                game.draw();

                DrawRectangle(offset, offset, cellCount * cellSize, cellCount * cellSize, ColorAlpha(BLACK, 0.3f));
        
                int pauseWidth = MeasureText("PAUSED", 40);
                DrawText("PAUSED", (windowWidth - pauseWidth) / 2, GetScreenHeight()/2 - 40, 40, darkGreen);
                
                Rectangle resumeBtn = { btnX, (float)GetScreenHeight()/2 + 10, btnWidth, btnHeight };
                if (DrawButton(resumeBtn, "RESUME", 24, darkGreen, green, WHITE)) {
                    currentState = STATE_GAMEPLAY;
                }
                break;
            }

            case STATE_HIGHSCORE:{
                int titleWidth = MeasureText("LEADERBOARD", 36);
                DrawText("LEADERBOARD", (windowWidth-titleWidth)/2, offset + 40, 36, darkGreen);
                
                DrawLineEx(Vector2{btnX, (float)offset + 90}, Vector2{btnX + btnWidth, (float)offset + 90}, 3, darkGreen);

                for(int i = 0; i < 5; ++i){
                    int displayScore = (i < (int)highScoreList.size()) ? highScoreList[i] : 0;

                    const char* suffix = (i ==0) ? "st" : (i==1) ? "nd" : (i==2) ? "rd" : "th";
                    const char* rankText = TextFormat("%i%s", i+1, suffix);
                    const char* scoreText = TextFormat("%i", displayScore);
                    
                    DrawText(rankText, btnX - 20, offset + 130 + (i * 65), 35, darkGreen);
                    
                    DrawText(scoreText, btnX + btnWidth + 120, offset + 130 + (i * 65), 35, darkGreen);

                }

                
                if(DrawButton(backBtn, "BACK", 24, darkGreen, green, WHITE)){
                    currentState = STATE_MENU;
                };
                break;
            }

            case STATE_OPTIONS:{
                int optTitleWidth = MeasureText("OPTIONS", 30);
                DrawText("OPTIONS", (windowWidth - optTitleWidth) / 2, offset + 60, 30, darkGreen);

                const char* soundText = soundEnabled ? "SOUND: ON" : "SOUND: OFF";
                if(DrawButton(soundToggleBtn, soundText, 22, darkGreen, green, WHITE)){
                    soundEnabled = !soundEnabled;
                    SaveSettings();
                }

                const char* modeText = (currentMode == MODE_CLASSIC) ? "MODE: CLASSIC" : "MODE: NO WALL";
                if(DrawButton(gameModeBtn, modeText, 22, darkGreen, green, WHITE)){
                    if(currentMode == MODE_CLASSIC){
                        currentMode = MODE_NO_WALL;
                    }
                    else{
                        currentMode = MODE_CLASSIC;
                    }

                    SaveSettings();
                }

                const char* diffText = "SPEED: NORMAL";
                if(currentDiff == DIFF_EASY){
                    diffText = "SPEED: SLOW";
                }
                else if(currentDiff == DIFF_HARD){
                    diffText = "SPEED: FAST";
                }

                if(DrawButton(diffBtn, diffText, 22, darkGreen, green, WHITE)){
                    if(currentDiff == DIFF_EASY){
                        currentDiff = DIFF_NORMAL;
                        snakeSpeed = 0.15;
                    }
                    else if(currentDiff == DIFF_NORMAL){
                        currentDiff = DIFF_HARD;
                        snakeSpeed = 0.07;
                    }
                    else{
                        currentDiff = DIFF_EASY;
                        snakeSpeed = 0.30;
                    }

                    SaveSettings();
                }

                if (DrawButton(backBtn, "BACK", 24, darkGreen, green, WHITE)){
                    currentState = STATE_MENU;
                
                }
                break;
        }
    }

    EndDrawing();

    }
    CloseWindow();
    return 0;

}