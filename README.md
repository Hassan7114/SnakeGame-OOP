\# Snake Game — C++ OOP Project



\## Project Overview

Snake Game is a graphical 2D game developed using C++ and SFML 3.1.0. The player controls a snake, collects food, increases their score, and tries to avoid hitting the walls or the snake's own body.



This project was developed as an Object-Oriented Programming Lab group project.



\## Features

\- Graphical game interface

\- Main menu

\- Three difficulty levels: Easy, Medium, and Hard

\- Player name entry

\- Snake movement and food collection

\- Score tracking

\- Wall and self-collision detection

\- Pause and resume

\- Sound effects

\- Game-over screen

\- Top-five leaderboard

\- Saved player scores using file handling



\## Technologies Used

\- C++

\- C++17

\- SFML 3.1.0

\- CMake

\- Visual Studio



\## Object-Oriented Programming Concepts

The project demonstrates:



1\. Classes and Objects

2\. Constructors and Destructors

3\. Encapsulation

4\. Abstraction

5\. Inheritance

6\. Multiple Inheritance

7\. Function Overloading

8\. Function Overriding

9\. Runtime Polymorphism

10\. Static Members

11\. Friend Functions

12\. Operator Overloading

13\. Templates

14\. Exception Handling

15\. File Handling

16\. STL Containers and Algorithms



\## Controls

\- Arrow keys: Control snake movement

\- Enter: Confirm selections

\- Escape: Return or go back

\- Backspace: Delete a character during name entry

\- Keys 1, 2, and 3: Select difficulty



\*Check these controls against the final version of the game before submission.\*



\## Project Structure

```text

SnakeGame/

│

├── CMakeLists.txt

├── README.md

├── .gitignore

│

└── src/

&#x20;   └── main.cpp

```



\## How to Build and Run

1\. Install Visual Studio with Desktop Development with C++.

2\. Open the SnakeGame folder in Visual Studio.

3\. Allow CMake to configure the project.

4\. Build the SnakeGame target.

5\. Run the project.



SFML is downloaded through CMake FetchContent when the project is configured.



\## Data Files

The game uses text files to store player scores and leaderboard information:

\- `highscore.txt`

\- `leaderboard.txt`



These files are created or updated when the game saves scores.



\## Team Members

\*\*Student 1:\*\* \[M. Hassan (09-131252-048)]



\*\*Student 2:\*\* \[Salman Bahram (09-131252-074)]



\*\*Course:\*\* Object-Oriented Programming Lab



\*\*Program:\*\* BSE-3 (Special)



\*\*University:\*\* Bahria University H-11 campus, Islamabad



\## Future Improvements

\- Background music

\- More snake skins

\- Additional game modes

\- Improved graphics and animations

\- Online leaderboard



\## Conclusion

This project demonstrates the practical use of C++ and Object-Oriented Programming concepts through a graphical Snake Game. It combines game logic, graphics, sound, file handling, and object-oriented design in one application.

