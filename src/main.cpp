
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <random>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <sstream>

// ================= CONSTANTS =================

const unsigned int WINDOW_WIDTH = 800;
const unsigned int WINDOW_HEIGHT = 600;

const int CELL_SIZE = 24;
const int GRID_WIDTH = 32;
const int GRID_HEIGHT = 20;

const int BOARD_X = 16;
const int BOARD_Y = 80;

// ================= GAME STATES =================

enum class GameState
{
    MENU,
    SELECT_DIFFICULTY,
    ENTER_NAME,
    PLAYING,
    PAUSED,
    GAME_OVER,
    LEADERBOARD
};

enum class Difficulty
{
    EASY,
    MEDIUM,
    HARD
};

// ================= TEMPLATE =================

template <typename T>
T clampValue(T value, T minimum, T maximum)
{
    return std::max(minimum, std::min(value, maximum));
}

// ================= TIMER =================

class Timer
{
protected:
    float elapsedTime = 0.0f;

public:
    void resetTimer()
    {
        elapsedTime = 0.0f;
    }

    void updateTimer(float delta)
    {
        elapsedTime += delta;
    }

    float getElapsedTime() const
    {
        return elapsedTime;
    }
};

// ================= SCORE TRACKER =================

class ScoreTracker
{
protected:
    int score = 0;

public:
    void addPoints(int points)
    {
        score += points;
    }

    void addPoints(int points, int multiplier)
    {
        score += points * multiplier;
    }

    int getScore() const
    {
        return score;
    }

    void resetScore()
    {
        score = 0;
    }

    ScoreTracker& operator+=(int points)
    {
        score += points;
        return *this;
    }

    friend std::ostream& operator<<(
        std::ostream& output,
        const ScoreTracker& tracker)
    {
        output << tracker.score;
        return output;
    }
};

// ================= ABSTRACT ENTITY =================

class GameEntity
{
protected:
    static int liveEntities;

public:
    GameEntity()
    {
        liveEntities++;
    }

    virtual ~GameEntity()
    {
        liveEntities--;
    }

    virtual void draw(sf::RenderWindow& window) = 0;

    static int getLiveEntities()
    {
        return liveEntities;
    }
};

int GameEntity::liveEntities = 0;

// ================= SNAKE =================

class Snake : public GameEntity
{
private:
    std::vector<sf::Vector2i> body;

public:
    Snake()
    {
        reset();
    }

    void reset()
    {
        body.clear();

        body.push_back({ 10, 10 });
        body.push_back({ 9, 10 });
        body.push_back({ 8, 10 });
    }

    void move(sf::Vector2i direction)
    {
        sf::Vector2i newHead = body.front() + direction;

        body.insert(body.begin(), newHead);
        body.pop_back();
    }

    void grow()
    {
        body.push_back(body.back());
    }

    sf::Vector2i getHead() const
    {
        return body.front();
    }

    const std::vector<sf::Vector2i>& getBody() const
    {
        return body;
    }

    bool hitsItself() const
    {
        for (size_t i = 1; i < body.size(); i++)
        {
            if (body[i] == body[0])
                return true;
        }

        return false;
    }

    bool hitsWall() const
    {
        sf::Vector2i head = body.front();

        return head.x < 0 ||
            head.x >= GRID_WIDTH ||
            head.y < 0 ||
            head.y >= GRID_HEIGHT;
    }

    void draw(sf::RenderWindow& window) override
    {
        sf::RectangleShape segment(
            sf::Vector2f(
                static_cast<float>(CELL_SIZE - 2),
                static_cast<float>(CELL_SIZE - 2)
            )
        );

        for (size_t i = 0; i < body.size(); i++)
        {
            segment.setPosition(
                sf::Vector2f(
                    static_cast<float>(BOARD_X + body[i].x * CELL_SIZE),
                    static_cast<float>(BOARD_Y + body[i].y * CELL_SIZE)
                )
            );

            if (i == 0)
                segment.setFillColor(sf::Color(80, 255, 100));
            else
                segment.setFillColor(sf::Color(20, 180, 80));

            window.draw(segment);
        }
    }
};

// ================= FOOD =================

class Food : public GameEntity
{
private:
    sf::Vector2i position;

public:
    Food()
    {
        position = { 15, 10 };
    }

    void setPosition(sf::Vector2i newPosition)
    {
        position = newPosition;
    }

    sf::Vector2i getPosition() const
    {
        return position;
    }

    void draw(sf::RenderWindow& window) override
    {
        sf::CircleShape foodShape(10.0f);

        foodShape.setFillColor(sf::Color::Red);

        foodShape.setPosition(
            sf::Vector2f(
                static_cast<float>(BOARD_X + position.x * CELL_SIZE + 2),
                static_cast<float>(BOARD_Y + position.y * CELL_SIZE + 2)
            )
        );

        window.draw(foodShape);
    }
};

// ================= PLAYER RECORD =================

struct PlayerRecord
{
    std::string name;
    int score;
};

// ================= SCORE MANAGER =================

class ScoreManager
{
private:
    std::vector<PlayerRecord> records;

public:
    ScoreManager()
    {
        loadRecords();
    }

    void loadRecords()
    {
        records.clear();

        std::ifstream file("leaderboard.txt");

        if (!file.is_open())
            return;

        std::string line;

        while (std::getline(file, line))
        {
            std::stringstream stream(line);

            std::string scoreText;
            std::string playerName;

            if (std::getline(stream, scoreText, '|'))
            {
                try
                {
                    int savedScore = std::stoi(scoreText);

                    if (std::getline(stream, playerName))
                    {
                        if (playerName.empty())
                            playerName = "Player";
                    }
                    else
                    {
                        playerName = "Player";
                    }

                    records.push_back({ playerName, savedScore });
                }
                catch (...)
                {
                    // Ignore invalid records.
                }
            }
        }

        sortRecords();
    }

    void sortRecords()
    {
        std::sort(
            records.begin(),
            records.end(),
            [](const PlayerRecord& a, const PlayerRecord& b)
            {
                return a.score > b.score;
            }
        );

        if (records.size() > 5)
            records.resize(5);
    }

    void addRecord(const std::string& name, int score)
    {
        records.push_back({ name, score });

        sortRecords();

        saveRecords();
    }

    void saveRecords()
    {
        std::ofstream file("leaderboard.txt");

        for (const auto& record : records)
        {
            file << record.score
                << "|"
                << record.name
                << "\n";
        }
    }

    const std::vector<PlayerRecord>& getRecords() const
    {
        return records;
    }
};

// ================= SOUND MANAGER =================

class SoundManager
{
private:
    sf::SoundBuffer eatBuffer;
    sf::SoundBuffer gameOverBuffer;

    sf::Sound eatSound;
    sf::Sound gameOverSound;

    bool ready = false;

    void createTone(
        sf::SoundBuffer& buffer,
        float frequency,
        float duration)
    {
        const unsigned int sampleRate = 44100;

        std::vector<std::int16_t> samples;

        unsigned int count =
            static_cast<unsigned int>(sampleRate * duration);

        samples.reserve(count);

        for (unsigned int i = 0; i < count; i++)
        {
            float time = static_cast<float>(i) / sampleRate;

            float wave =
                std::sin(2.0f * 3.14159265f * frequency * time);

            float fade =
                1.0f - static_cast<float>(i) / count;

            float value = wave * fade * 10000.0f;

            samples.push_back(
                static_cast<std::int16_t>(value)
            );
        }

        std::vector<sf::SoundChannel> channels =
        {
            sf::SoundChannel::Mono
        };

        const bool loaded = buffer.loadFromSamples(
            samples.data(),
            samples.size(),
            1,
            sampleRate,
            channels
        );

        if (!loaded)
        {
            throw std::runtime_error("Could not create sound.");
        }
    }

public:
    SoundManager()
        : eatSound(eatBuffer),
        gameOverSound(gameOverBuffer)
    {
        try
        {
            createTone(eatBuffer, 900.0f, 0.12f);
            createTone(gameOverBuffer, 180.0f, 0.45f);

            ready = true;
        }
        catch (...)
        {
            ready = false;
        }
    }

    void playEat()
    {
        if (ready)
            eatSound.play();
    }

    void playGameOver()
    {
        if (ready)
            gameOverSound.play();
    }
};

// ================= MAIN GAME CLASS =================

class Game : public Timer, public ScoreTracker
{
private:
    sf::RenderWindow window;
    sf::Font font;

    Snake snake;
    Food food;

    SoundManager sound;
    ScoreManager scoreManager;

    GameState state = GameState::MENU;
    Difficulty difficulty = Difficulty::MEDIUM;

    std::string playerName;

    sf::Vector2i direction = { 1, 0 };
    sf::Vector2i nextDirection = { 1, 0 };

    std::mt19937 randomEngine;

    sf::Clock frameClock;

    float movementAccumulator = 0.0f;

    float getMovementDelay() const
    {
        switch (difficulty)
        {
        case Difficulty::EASY:
            return 0.22f;

        case Difficulty::MEDIUM:
            return 0.14f;

        case Difficulty::HARD:
            return 0.08f;
        }

        return 0.14f;
    }

    std::string getDifficultyName() const
    {
        switch (difficulty)
        {
        case Difficulty::EASY:
            return "Easy";

        case Difficulty::MEDIUM:
            return "Medium";

        case Difficulty::HARD:
            return "Hard";
        }

        return "Medium";
    }

    void drawText(
        const std::string& message,
        float x,
        float y,
        unsigned int size,
        sf::Color color = sf::Color::White)
    {
        sf::Text text(font, message, size);

        text.setFillColor(color);
        text.setPosition({ x, y });

        window.draw(text);
    }

    void resetGame()
    {
        snake.reset();

        direction = { 1, 0 };
        nextDirection = { 1, 0 };

        resetScore();
        resetTimer();

        movementAccumulator = 0.0f;

        spawnFood();
    }

    void spawnFood()
    {
        std::uniform_int_distribution<int> xDistribution(
            0, GRID_WIDTH - 1
        );

        std::uniform_int_distribution<int> yDistribution(
            0, GRID_HEIGHT - 1
        );

        bool validPosition = false;

        while (!validPosition)
        {
            sf::Vector2i newPosition(
                xDistribution(randomEngine),
                yDistribution(randomEngine)
            );

            validPosition = true;

            for (const auto& part : snake.getBody())
            {
                if (part == newPosition)
                {
                    validPosition = false;
                    break;
                }
            }

            if (validPosition)
                food.setPosition(newPosition);
        }
    }

    void startGame()
    {
        resetGame();
        state = GameState::PLAYING;
    }

    void finishGame()
    {
        state = GameState::GAME_OVER;

        sound.playGameOver();

        scoreManager.addRecord(playerName, getScore());

        std::ofstream highScoreFile("highscore.txt");

        if (highScoreFile.is_open())
            highScoreFile << getScore();
    }

    void handleDirection(sf::Vector2i newDirection)
    {
        if (newDirection.x == -direction.x &&
            newDirection.y == -direction.y)
        {
            return;
        }

        nextDirection = newDirection;
    }

    void updateGame(float delta)
    {
        if (state != GameState::PLAYING)
            return;

        updateTimer(delta);

        movementAccumulator += delta;

        if (movementAccumulator >= getMovementDelay())
        {
            movementAccumulator = 0.0f;

            direction = nextDirection;

            snake.move(direction);

            if (snake.hitsWall() || snake.hitsItself())
            {
                finishGame();
                return;
            }

            if (snake.getHead() == food.getPosition())
            {
                snake.grow();

                addPoints(10);

                sound.playEat();

                spawnFood();
            }
        }
    }

    void drawBoard()
    {
        sf::RectangleShape board(
            sf::Vector2f(
                static_cast<float>(GRID_WIDTH * CELL_SIZE),
                static_cast<float>(GRID_HEIGHT * CELL_SIZE)
            )
        );

        board.setPosition(
            {
                static_cast<float>(BOARD_X),
                static_cast<float>(BOARD_Y)
            }
        );

        board.setFillColor(sf::Color(25, 30, 35));
        board.setOutlineColor(sf::Color(100, 100, 100));
        board.setOutlineThickness(2.0f);

        window.draw(board);

        sf::VertexArray grid(sf::PrimitiveType::Lines);

        for (int x = 1; x < GRID_WIDTH; x++)
        {
            float position = static_cast<float>(
                BOARD_X + x * CELL_SIZE
                );

            grid.append(sf::Vertex{
                sf::Vector2f(
                    position,
                    static_cast<float>(BOARD_Y)
                ),
                sf::Color(45, 50, 55)
                });

            grid.append(sf::Vertex{
                sf::Vector2f(
                    position,
                    static_cast<float>(
                        BOARD_Y + GRID_HEIGHT * CELL_SIZE
                    )
                ),
                sf::Color(45, 50, 55)
                });
        }

        for (int y = 1; y < GRID_HEIGHT; y++)
        {
            float position = static_cast<float>(
                BOARD_Y + y * CELL_SIZE
                );

            grid.append(sf::Vertex{
                sf::Vector2f(
                    static_cast<float>(BOARD_X),
                    position
                ),
                sf::Color(45, 50, 55)
                });

            grid.append(sf::Vertex{
                sf::Vector2f(
                    static_cast<float>(
                        BOARD_X + GRID_WIDTH * CELL_SIZE
                    ),
                    position
                ),
                sf::Color(45, 50, 55)
                });
        }

        window.draw(grid);
    }

    void drawGame()
    {
        drawText("SNAKE GAME", 20, 15, 28,
            sf::Color(80, 255, 100));

        drawText("Player: " + playerName, 20, 48, 17);

        drawText(
            "Score: " + std::to_string(getScore()),
            300, 48, 17
        );

        drawText(
            "Difficulty: " + getDifficultyName(),
            550, 48, 17
        );

        drawBoard();

        std::vector<GameEntity*> entities =
        {
            &snake,
            &food
        };

        for (GameEntity* entity : entities)
        {
            entity->draw(window);
        }

        drawText(
            "Arrow Keys / WASD: Move",
            20, 565, 15,
            sf::Color(180, 180, 180)
        );

        drawText(
            "P: Pause",
            600, 565, 15,
            sf::Color(180, 180, 180)
        );
    }

    void drawMenu()
    {
        drawText(
            "SNAKE GAME",
            250, 120, 48,
            sf::Color(80, 255, 100)
        );

        drawText("Press ENTER to Play", 285, 250, 24);
        drawText("Press L for Leaderboard", 285, 310, 22);
        drawText("Press ESC to Exit", 285, 370, 22);

        drawText(
            "A classic snake game",
            300, 470, 18,
            sf::Color(170, 170, 170)
        );
    }

    void drawDifficultyScreen()
    {
        drawText(
            "SELECT DIFFICULTY",
            220, 120, 36,
            sf::Color(80, 255, 100)
        );

        drawText("1 - EASY (Slow)", 290, 230, 25);
        drawText("2 - MEDIUM (Normal)", 290, 290, 25);
        drawText("3 - HARD (Fast)", 290, 350, 25);

        drawText(
            "Selected: " + getDifficultyName(),
            290, 420, 23,
            sf::Color::Yellow
        );

        drawText("Press ENTER to continue", 265, 490, 20);
        drawText("Press ESC to return", 290, 530, 18);
    }

    void drawNameScreen()
    {
        drawText(
            "ENTER YOUR NAME",
            220, 150, 36,
            sf::Color(80, 255, 100)
        );

        drawText(
            "Player: " + playerName + "_",
            250, 260, 27
        );

        drawText(
            "Type your name (maximum 15 characters)",
            190, 340, 18
        );

        drawText(
            "ENTER to start | BACKSPACE to delete",
            185, 410, 18
        );

        drawText("ESC to return", 320, 465, 18);
    }

    void drawPausedScreen()
    {
        drawGame();

        sf::RectangleShape overlay(
            sf::Vector2f(800.0f, 600.0f)
        );

        overlay.setFillColor(sf::Color(0, 0, 0, 180));

        window.draw(overlay);

        drawText(
            "GAME PAUSED",
            275, 230, 40,
            sf::Color::Yellow
        );

        drawText("Press P or ENTER to Resume", 230, 310, 22);
        drawText("Press M for Main Menu", 265, 370, 20);
    }

    void drawGameOver()
    {
        drawGame();

        sf::RectangleShape overlay(
            sf::Vector2f(800.0f, 600.0f)
        );

        overlay.setFillColor(sf::Color(0, 0, 0, 190));

        window.draw(overlay);

        drawText(
            "GAME OVER",
            285, 190, 42,
            sf::Color::Red
        );

        drawText("Player: " + playerName, 310, 265, 22);

        drawText(
            "Final Score: " + std::to_string(getScore()),
            285, 310, 24,
            sf::Color::Yellow
        );

        drawText("R - Play Again", 305, 385, 21);
        drawText("M - Main Menu", 305, 430, 21);
    }

    void drawLeaderboard()
    {
        drawText(
            "TOP 5 LEADERBOARD",
            215, 90, 36,
            sf::Color(80, 255, 100)
        );

        const auto& records = scoreManager.getRecords();

        if (records.empty())
        {
            drawText("No records yet!", 310, 220, 23);
        }

        for (size_t i = 0; i < records.size(); i++)
        {
            std::string line =
                std::to_string(i + 1) +
                ". " +
                records[i].name +
                " - " +
                std::to_string(records[i].score);

            drawText(
                line,
                250,
                190 + static_cast<float>(i) * 55,
                23
            );
        }

        drawText("Press ESC to return", 285, 520, 20);
    }

    void handleEvents()
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }

            if (const auto* key =
                event->getIf<sf::Event::KeyPressed>())
            {
                if (state == GameState::MENU)
                {
                    if (key->code == sf::Keyboard::Key::Enter)
                    {
                        state = GameState::SELECT_DIFFICULTY;
                    }
                    else if (key->code == sf::Keyboard::Key::L)
                    {
                        state = GameState::LEADERBOARD;
                    }
                    else if (key->code == sf::Keyboard::Key::Escape)
                    {
                        window.close();
                    }
                }

                else if (state == GameState::SELECT_DIFFICULTY)
                {
                    if (key->code == sf::Keyboard::Key::Num1 ||
                        key->code == sf::Keyboard::Key::Numpad1)
                    {
                        difficulty = Difficulty::EASY;
                    }
                    else if (key->code == sf::Keyboard::Key::Num2 ||
                        key->code == sf::Keyboard::Key::Numpad2)
                    {
                        difficulty = Difficulty::MEDIUM;
                    }
                    else if (key->code == sf::Keyboard::Key::Num3 ||
                        key->code == sf::Keyboard::Key::Numpad3)
                    {
                        difficulty = Difficulty::HARD;
                    }
                    else if (key->code == sf::Keyboard::Key::Enter)
                    {
                        playerName.clear();
                        state = GameState::ENTER_NAME;
                    }
                    else if (key->code == sf::Keyboard::Key::Escape)
                    {
                        state = GameState::MENU;
                    }
                }

                else if (state == GameState::ENTER_NAME)
                {
                    if (key->code == sf::Keyboard::Key::Enter)
                    {
                        if (!playerName.empty())
                            startGame();
                    }
                    else if (key->code == sf::Keyboard::Key::Backspace)
                    {
                        if (!playerName.empty())
                            playerName.pop_back();
                    }
                    else if (key->code == sf::Keyboard::Key::Escape)
                    {
                        state = GameState::SELECT_DIFFICULTY;
                    }
                }

                else if (state == GameState::PLAYING)
                {
                    if (key->code == sf::Keyboard::Key::Up ||
                        key->code == sf::Keyboard::Key::W)
                    {
                        handleDirection({ 0, -1 });
                    }
                    else if (key->code == sf::Keyboard::Key::Down ||
                        key->code == sf::Keyboard::Key::S)
                    {
                        handleDirection({ 0, 1 });
                    }
                    else if (key->code == sf::Keyboard::Key::Left ||
                        key->code == sf::Keyboard::Key::A)
                    {
                        handleDirection({ -1, 0 });
                    }
                    else if (key->code == sf::Keyboard::Key::Right ||
                        key->code == sf::Keyboard::Key::D)
                    {
                        handleDirection({ 1, 0 });
                    }
                    else if (key->code == sf::Keyboard::Key::P)
                    {
                        state = GameState::PAUSED;
                    }
                }

                else if (state == GameState::PAUSED)
                {
                    if (key->code == sf::Keyboard::Key::P ||
                        key->code == sf::Keyboard::Key::Enter)
                    {
                        state = GameState::PLAYING;
                    }
                    else if (key->code == sf::Keyboard::Key::M)
                    {
                        state = GameState::MENU;
                    }
                }

                else if (state == GameState::GAME_OVER)
                {
                    if (key->code == sf::Keyboard::Key::R)
                    {
                        playerName.clear();
                        state = GameState::ENTER_NAME;
                    }
                    else if (key->code == sf::Keyboard::Key::M)
                    {
                        state = GameState::MENU;
                    }
                }

                else if (state == GameState::LEADERBOARD)
                {
                    if (key->code == sf::Keyboard::Key::Escape)
                    {
                        state = GameState::MENU;
                    }
                }
            }

            if (state == GameState::ENTER_NAME)
            {
                if (const auto* textEvent =
                    event->getIf<sf::Event::TextEntered>())
                {
                    if (textEvent->unicode >= 32 &&
                        textEvent->unicode <= 126 &&
                        playerName.size() < 15)
                    {
                        playerName +=
                            static_cast<char>(textEvent->unicode);
                    }
                }
            }
        }
    }

public:
    static int gamesStarted;

    Game()
        : window(
            sf::VideoMode({ WINDOW_WIDTH, WINDOW_HEIGHT }),
            "Snake Game - Stage 9"
        ),
        randomEngine(std::random_device{}())
    {
        window.setFramerateLimit(60);

        if (!font.openFromFile("C:/Windows/Fonts/arial.ttf"))
        {
            throw std::runtime_error(
                "Could not load Arial font."
            );
        }

        gamesStarted++;
    }

    void run()
    {
        while (window.isOpen())
        {
            float delta = frameClock.restart().asSeconds();

            delta = clampValue(delta, 0.0f, 0.1f);

            handleEvents();

            updateGame(delta);

            window.clear(sf::Color(15, 18, 22));

            switch (state)
            {
            case GameState::MENU:
                drawMenu();
                break;

            case GameState::SELECT_DIFFICULTY:
                drawDifficultyScreen();
                break;

            case GameState::ENTER_NAME:
                drawNameScreen();
                break;

            case GameState::PLAYING:
                drawGame();
                break;

            case GameState::PAUSED:
                drawPausedScreen();
                break;

            case GameState::GAME_OVER:
                drawGameOver();
                break;

            case GameState::LEADERBOARD:
                drawLeaderboard();
                break;
            }

            window.display();
        }
    }
};

int Game::gamesStarted = 0;

// ================= MAIN =================

int main()
{
    try
    {
        Game game;
        game.run();
    }
    catch (const std::exception& error)
    {
        std::cout << "Game Error: "
            << error.what()
            << std::endl;

        return 1;
    }

    return 0;
}
