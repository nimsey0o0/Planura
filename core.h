// Core logic for Planura (no GUI code here).
#pragma once
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// TEMPLATE + EXCEPTION: one range check that works for any comparable type
template <typename T>
T requireInRange(T value, T low, T high) {
    if (value < low || value > high) throw std::out_of_range("Value out of range");
    return value;
}

// Base class
class Item {
public:
    explicit Item(const std::string& title) : title_(title) {
        // INPUT VALIDATION
        if (title.find_first_not_of(' ') == std::string::npos)
            throw std::invalid_argument("Title cannot be empty");
        if (title.find_first_of("\t\r\n") != std::string::npos)
            throw std::invalid_argument("Title cannot contain tabs or new lines");
    }
    virtual ~Item() = default;
    virtual std::string summary() const { return title_; }
    const std::string& title() const { return title_; }
private:
    std::string title_;
};

// Rejects empty text and characters that would break the save file
inline std::string clean(const std::string& text) {
    if (text.find_first_not_of(' ') == std::string::npos) throw std::invalid_argument("Please fill in every box");
    if (text.find_first_of("\t\r\n") != std::string::npos) throw std::invalid_argument("No tabs or new lines, please");
    return text;
}

// INHERITANCE: a Task is an Item with a subject, due date and status
class Task : public Item {
public:
    Task(const std::string& title, const std::string& subject, const std::string& due, bool done = false)
        : Item(title), subject_(subject), due_(due), done_(done) {}
    std::string summary() const override {
        return std::string(done_ ? "[Done] " : "[To do] ") + title() + "  |  " + subject_ + "  |  due " + due_;
    }
    const std::string& subject() const { return subject_; }
    const std::string& due() const { return due_; }
    bool done() const { return done_; }
    void markDone() { done_ = true; }
private:
    std::string subject_, due_;
    bool done_;
};

struct Card { std::string subject, question, answer, wrong1, wrong2; };
struct Link { std::string name, url; };

class Planner {
public:
    std::vector<std::string> subjects = {"English", "Calculus", "Political Science", "Computer Science"};
    // 2D VECTOR: xp[subject][0] = task XP, xp[subject][1] = best quiz XP
    std::vector<std::vector<int>> xp = std::vector<std::vector<int>>(4, std::vector<int>(2, 0));
    // POINTERS: smart pointers to tasks
    std::vector<std::unique_ptr<Task>> tasks;
    std::vector<Card> cards;               // the student's own quiz questions
    std::vector<Link> links;               // resources
    std::map<std::string, std::string> notes;  // date -> note

    int indexOf(const std::string& subject) const {
        auto it = std::find(subjects.begin(), subjects.end(), subject);
        if (it == subjects.end()) throw std::invalid_argument("Unknown subject");
        return static_cast<int>(it - subjects.begin());
    }
    void addSubject(const std::string& name) {
        clean(name);
        if (std::find(subjects.begin(), subjects.end(), name) != subjects.end())
            throw std::invalid_argument("You already have that subject");
        subjects.push_back(name);
        xp.push_back(std::vector<int>(2, 0));
    }
    void addTask(const std::string& title, const std::string& subject, const std::string& due) {
        indexOf(subject);
        tasks.push_back(std::make_unique<Task>(title, subject, due));
    }
    void completeTask(int index) {
        Task* task = tasks.at(requireInRange(index, 0, static_cast<int>(tasks.size()) - 1)).get();
        if (task->done()) throw std::logic_error("That task is already done");
        task->markDone();
        xp[indexOf(task->subject())][0] += 10;
    }
    void removeTask(int index) {
        requireInRange(index, 0, static_cast<int>(tasks.size()) - 1);
        tasks.erase(tasks.begin() + index);
    }
    void addCard(const Card& c) {
        indexOf(c.subject);
        clean(c.question); clean(c.answer); clean(c.wrong1); clean(c.wrong2);
        if (c.answer == c.wrong1 || c.answer == c.wrong2) throw std::invalid_argument("Wrong answers must differ");
        cards.push_back(c);
    }
    void addLink(const std::string& name, const std::string& url) { links.push_back({clean(name), clean(url)}); }
    void setNote(const std::string& date, std::string text) {
        std::replace(text.begin(), text.end(), '\n', '\v');  // keep one line per note
        std::replace(text.begin(), text.end(), '\t', ' ');
        if (text.empty()) notes.erase(date); else notes[date] = text;
    }
    std::string note(const std::string& date) const {
        auto it = notes.find(date);
        if (it == notes.end()) return "";
        std::string text = it->second;
        std::replace(text.begin(), text.end(), '\v', '\n');
        return text;
    }
    // Only the best score counts, so repeating a quiz cannot farm XP
    void recordQuiz(const std::string& subject, int correct) {
        int& best = xp[indexOf(subject)][1];
        best = std::max(best, requireInRange(correct, 0, 3) * 5);
    }
    int totalXp() const {
        int total = 0;
        for (const auto& row : xp)
            for (int value : row) total += value;
        return total;
    }
    int level() const { return totalXp() / 50 + 1; }
    std::string badge() const {
        if (totalXp() >= 100) return "Scholar";
        if (totalXp() >= 50) return "Achiever";
        if (totalXp() >= 10) return "Starter";
        return "None yet";
    }

    // FILE I/O: one record per line, fields separated by tabs
    void save(const std::string& path) const {
        const std::string temp = path + ".tmp";
        std::ofstream out(temp);
        for (size_t i = 0; i < subjects.size(); ++i)
            out << "S\t" << subjects[i] << '\t' << xp[i][0] << '\t' << xp[i][1] << '\n';
        for (const auto& t : tasks)
            out << "T\t" << t->subject() << '\t' << t->done() << '\t' << t->due() << '\t' << t->title() << '\n';
        for (const auto& c : cards)
            out << "Q\t" << c.subject << '\t' << c.question << '\t' << c.answer << '\t' << c.wrong1 << '\t' << c.wrong2 << '\n';
        for (const auto& l : links) out << "L\t" << l.name << '\t' << l.url << '\n';
        for (const auto& [date, text] : notes) out << "N\t" << date << '\t' << text << '\n';
        out.close();
        if (!out || std::rename(temp.c_str(), path.c_str()) != 0)
            throw std::runtime_error("Could not save your data");
    }
    void load(const std::string& path) {
        std::ifstream in(path);
        if (!in) return;  // first run: nothing saved yet
        Planner p;
        p.subjects.clear();
        p.xp.clear();
        std::string line;
        while (std::getline(in, line)) {
            std::istringstream stream(line);
            std::vector<std::string> f;
            for (std::string part; std::getline(stream, part, '\t');) f.push_back(part);
            auto need = [&](size_t n) { if (f.size() != n) throw std::runtime_error("Save file is damaged"); };
            if (f.empty()) continue;
            if (f[0] == "S") { need(4); p.subjects.push_back(f[1]); p.xp.push_back({std::stoi(f[2]), std::stoi(f[3])}); }
            else if (f[0] == "T") { need(5); p.tasks.push_back(std::make_unique<Task>(f[4], f[1], f[3], f[2] == "1")); }
            else if (f[0] == "Q") { need(6); p.cards.push_back({f[1], f[2], f[3], f[4], f[5]}); }
            else if (f[0] == "L") { need(3); p.links.push_back({f[1], f[2]}); }
            else if (f[0] == "N") { need(3); p.notes[f[1]] = f[2]; }
            else throw std::runtime_error("Save file is damaged");
        }
        if (p.subjects.empty()) throw std::runtime_error("Save file is damaged");
        *this = std::move(p);
    }
};

// AGGREGATION: the ID card uses a Planner that it does not own
class IdCard {
public:
    IdCard(const std::string& name, const Planner* planner) : name_(name), planner_(planner) {
        if (!planner) throw std::invalid_argument("No planner");
    }
    std::string text() const {
        return "STUDENT ID (MOCK - NOT OFFICIAL)\n\nName: " + name_ +
               "\nLevel: " + std::to_string(planner_->level()) +
               "\nXP: " + std::to_string(planner_->totalXp()) +
               "\nBadge: " + planner_->badge();
    }
private:
    std::string name_;
    const Planner* planner_;
};
