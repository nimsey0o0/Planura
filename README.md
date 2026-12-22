# Planura
*Plan with an aura*

A C++ / Qt study planner for CSC 211H (Dr. Azhar).

## Run it (Mac)
Open CMakeLists.txt in Qt Creator, choose a Qt 6 desktop kit, then press Run.

## Inspiration
(Write 2-3 sentences in your own words: why did you choose this?)

## Project Description
Students juggle tasks across several classes. Planura keeps tasks by subject and rewards progress with XP, levels and badges. It has custom subjects, a calendar with notes, a due-soon focus panel, quizzes with your own questions, saved resource links and a mock student ID card. It works offline; only web links need internet.

## Algorithm
1. Load saved data from a text file.
2. The user adds, completes or deletes tasks. Input is checked first.
3. A completed task gives 10 XP. Each correct quiz answer is worth 5 XP, and only the best score per subject counts.
4. Level = total XP / 50 + 1. Badges unlock at 10, 50 and 100 XP.
5. Data is saved after every change.

## C++ Concepts
| Concept | Where |
|---|---|
| 2D vectors | Planner::xp, QUESTIONS |
| Classes | Item, Task, Planner, IdCard, Card, Link |
| Inheritance and polymorphism | Task extends Item, overrides summary() |
| Aggregation | IdCard uses a Planner it does not own |
| Pointers | unique_ptr<Task>, const Planner* |
| Input validation | Item constructor, requireInRange |
| File I/O | Planner::save and load |
| Exception handling | throw in core.h, try/catch in main.cpp |
| Templates | requireInRange<T> |
| New technology | Qt Widgets GUI |

## Challenges
The original code was lost shortly before the deadline, so the project was rebuilt with a smaller scope. (Add the problems you run into.)

## Accomplishments
(Write what you learned.)

## Future Directions
Focus timer, study streaks, an aura that changes colour with progress, pop-up reminders, recurring class schedules and .ics calendar import.

## Credits
The code and this README draft were written with AI assistance (Claude, by Anthropic). Library: Qt 6.
