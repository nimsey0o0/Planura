// Qt Widgets interface for Planura.
#include <QtWidgets>
#include <algorithm>
#include <random>
#include "core.h"

struct Question { QString text; QStringList choices; QString answer; };
static QString qs(const std::string& s) { return QString::fromStdString(s); }

// 2D VECTOR: questions[subject][question]
static const std::vector<std::vector<Question>> QUESTIONS = {
    {{"Which sentence states an arguable claim?", {"Schools should start later.", "School starts at 8.", "Is school early?"}, "Schools should start later."},
     {"What is a comparison using 'like' or 'as'?", {"Metaphor", "Simile", "Irony"}, "Simile"},
     {"Where does a thesis statement usually appear?", {"In the introduction", "In the references", "In the title page"}, "In the introduction"}},
    {{"What is the derivative of x^2?", {"x", "2x", "x^3/3"}, "2x"},
     {"What is the derivative of sin(x)?", {"cos(x)", "-cos(x)", "-sin(x)"}, "cos(x)"},
     {"What is the integral of 2x dx?", {"2 + C", "x^2 + C", "2x^2 + C"}, "x^2 + C"}},
    {{"Which U.S. branch makes federal laws?", {"Executive", "Judicial", "Legislative"}, "Legislative"},
     {"How many U.S. senators does each state have?", {"1", "2", "4"}, "2"},
     {"What is the Bill of Rights?", {"The first ten amendments", "The first three articles", "A tax law"}, "The first ten amendments"}},
    {{"Which keyword makes a class member hidden from outside code?", {"public", "private", "virtual"}, "private"},
     {"What does a pointer store?", {"An address", "A loop", "A file"}, "An address"},
     {"Which block handles a thrown exception?", {"catch", "switch", "while"}, "catch"}}};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Planura");

    // Aura theme
    app.setStyle("Fusion");
    const QString darkCss = R"(
        QWidget { background: #17122B; color: #F4F1FF; font-size: 14px; }
        QLabel { background: transparent; }
        QLabel#tagline { font-size: 26px; font-weight: bold; color: #C4A7FF; }
        QLabel#slogan { font-size: 14px; font-style: italic; color: #C4A7FF; }
        QLabel#status { font-size: 18px; font-weight: bold; color: #7FE7DC; }
        QLineEdit, QComboBox, QDateEdit, QListWidget, QTableWidget, QAbstractItemView {
            background: #241C42; border: 1px solid #4B3B7A; border-radius: 6px; padding: 5px;
            selection-background-color: #7C5CE0; selection-color: white; }
        QHeaderView { border: none; padding: 0; }
        QHeaderView::section, QTableCornerButton::section {
            background: #33285C; color: #C4A7FF; border: none; padding: 6px; }
        QPushButton { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #6D4AD6, stop:1 #B0479E);
            color: white; border: none; border-radius: 8px; padding: 8px 14px; font-weight: bold; }
        QPushButton:hover { background: #8B6CF0; }
        QTextEdit { background: #241C42; border: 1px solid #4B3B7A; border-radius: 6px; }
        QTabWidget::pane { border: 1px solid #4B3B7A; }
        QTabBar::tab { background: #241C42; padding: 8px 18px; }
        QTabBar::tab:selected { background: #6D4AD6; color: white; }
        QLabel#focus { background: #241C42; border-radius: 8px; padding: 8px; }
    )";
    // Light mode swaps colours in the same stylesheet (order matters)
    auto applyTheme = [&](bool light) {
        QString css = darkCss;
        if (light) {
            const std::vector<std::pair<QString, QString>> swaps = {
                {"#241C42", "#FFFFFF"}, {"#F4F1FF", "#241C42"}, {"#17122B", "#F7F4FF"},
                {"#4B3B7A", "#CFC3F2"}, {"#33285C", "#ECE6FF"}, {"#C4A7FF", "#5B36C9"},
                {"#7FE7DC", "#0F7A72"}};
            for (const auto& [from, to] : swaps) css.replace(from, to);
        }
        app.setStyleSheet(css);
    };
    QSettings settings("Planura", "Planura");  // remembers the chosen mode
    applyTheme(settings.value("light", false).toBool());

    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    const std::string path = (dir + "/planura_v2.txt").toStdString();

    Planner planner;
    try {
        planner.load(path);
    } catch (const std::exception& e) {
        // keep a copy of the damaged file before starting fresh
        QFile::copy(QString::fromStdString(path), QString::fromStdString(path) + ".bak");
        QMessageBox::warning(nullptr, "Load error", e.what());
    }

    QWidget window;
    window.setWindowTitle("Planura - Plan with an aura");
    window.resize(860, 700);
    auto* layout = new QVBoxLayout(&window);

    auto* status = new QLabel;
    status->setObjectName("status");
    auto* focus = new QLabel;
    focus->setObjectName("focus");
    focus->setWordWrap(true);
    focus->setTextFormat(Qt::PlainText);

    // Add-task row
    auto* titleEdit = new QLineEdit;
    titleEdit->setPlaceholderText("Task title");
    auto* subjectBox = new QComboBox;
    auto* subjectButton = new QPushButton("+ Subject");
    auto* dateEdit = new QDateEdit(QDate::currentDate());
    dateEdit->setCalendarPopup(true);
    auto* addButton = new QPushButton("Add task");
    auto* inputRow = new QHBoxLayout;
    inputRow->addWidget(titleEdit, 1);
    inputRow->addWidget(subjectBox);
    inputRow->addWidget(subjectButton);
    inputRow->addWidget(dateEdit);
    inputRow->addWidget(addButton);

    auto* tabs = new QTabWidget;
    auto page = [&](const QString& name) {
        auto* w = new QWidget;
        auto* v = new QVBoxLayout(w);
        tabs->addTab(w, name);
        return v;
    };

    // Calendar tab
    auto* calendarPage = page("Calendar");
    auto* calendar = new QCalendarWidget;
    calendar->setGridVisible(true);
    calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    auto* dayList = new QListWidget;
    auto* noteEdit = new QTextEdit;
    noteEdit->setAcceptRichText(false);
    noteEdit->setPlaceholderText("Notes and reminders for this day");
    auto* noteButton = new QPushButton("Save note");
    auto* dayRow = new QHBoxLayout;
    auto* noteColumn = new QVBoxLayout;
    noteColumn->addWidget(noteEdit);
    noteColumn->addWidget(noteButton);
    dayRow->addWidget(dayList, 1);
    dayRow->addLayout(noteColumn, 1);
    calendarPage->addWidget(calendar, 2);
    calendarPage->addLayout(dayRow, 1);

    // Tasks tab
    auto* taskPage = page("Tasks");
    auto* list = new QListWidget;
    auto* doneButton = new QPushButton("Mark done (+10 XP)");
    auto* deleteButton = new QPushButton("Delete");
    auto* taskRow = new QHBoxLayout;
    taskRow->addWidget(doneButton);
    taskRow->addWidget(deleteButton);
    taskPage->addWidget(list);
    taskPage->addLayout(taskRow);

    // Progress tab
    auto* progressPage = page("Quiz and progress");
    auto* table = new QTableWidget(0, 2);
    table->setHorizontalHeaderLabels({"Task XP", "Best quiz XP"});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto* quizButton = new QPushButton("Quiz selected subject");
    auto* cardAddButton = new QPushButton("Add my own question");
    auto* cardButton = new QPushButton("My ID card");
    auto* quizRow = new QHBoxLayout;
    for (auto* b : {quizButton, cardAddButton, cardButton}) quizRow->addWidget(b);
    progressPage->addWidget(table);
    progressPage->addLayout(quizRow);

    // Resources tab
    auto* linkPage = page("Resources");
    auto* linkList = new QListWidget;
    auto* linkButton = new QPushButton("Add link");
    auto* openButton = new QPushButton("Open selected (needs internet)");
    auto* linkRow = new QHBoxLayout;
    linkRow->addWidget(linkButton);
    linkRow->addWidget(openButton);
    linkPage->addWidget(linkList);
    linkPage->addLayout(linkRow);

    auto* tagline = new QLabel("Planura");
    auto* slogan = new QLabel("Plan with an aura");
    slogan->setObjectName("slogan");
    tagline->setObjectName("tagline");
    auto* themeButton = new QPushButton("Light / Dark");
    auto* topRow = new QHBoxLayout;
    auto* titleColumn = new QVBoxLayout;
    titleColumn->setSpacing(0);
    titleColumn->addWidget(tagline);
    titleColumn->addWidget(slogan);
    topRow->addLayout(titleColumn, 1);
    topRow->addWidget(themeButton);
    layout->addLayout(topRow);
    layout->addWidget(status);
    layout->addWidget(focus);
    layout->addLayout(inputRow);
    layout->addWidget(tabs, 1);

    auto selectedDay = [&] { return calendar->selectedDate().toString(Qt::ISODate).toStdString(); };
    auto showDay = [&] {
        dayList->clear();
        for (const auto& t : planner.tasks)
            if (t->due() == selectedDay()) dayList->addItem(qs(t->summary()));
        noteEdit->setPlainText(qs(planner.note(selectedDay())));
    };
    auto refresh = [&] {
        const QString chosen = subjectBox->currentText();
        subjectBox->clear();
        QStringList names;
        for (const auto& s : planner.subjects) names << qs(s);
        subjectBox->addItems(names);
        if (names.contains(chosen)) subjectBox->setCurrentText(chosen);

        list->clear();
        for (const auto& t : planner.tasks) {
            const Item* item = t.get();  // base pointer calls Task::summary()
            list->addItem(qs(item->summary()));
        }
        table->setRowCount(static_cast<int>(planner.subjects.size()));
        table->setVerticalHeaderLabels(names);
        for (size_t r = 0; r < planner.xp.size(); ++r)
            for (size_t c = 0; c < planner.xp[r].size(); ++c)
                table->setItem(r, c, new QTableWidgetItem(QString::number(planner.xp[r][c])));
        linkList->clear();
        for (const auto& l : planner.links) linkList->addItem(qs(l.name + "  -  " + l.url));

        // Weekday header and weekends follow the current theme
        const bool light = settings.value("light", false).toBool();
        QTextCharFormat header;
        header.setBackground(QColor(light ? "#ECE6FF" : "#33285C"));
        header.setForeground(QColor(light ? "#5B36C9" : "#C4A7FF"));
        calendar->setHeaderTextFormat(header);
        QTextCharFormat weekend;
        weekend.setForeground(QColor(light ? "#B0479E" : "#FF9EDB"));
        calendar->setWeekdayTextFormat(Qt::Saturday, weekend);
        calendar->setWeekdayTextFormat(Qt::Sunday, weekend);

        // Mark calendar days that have tasks or notes
        calendar->setDateTextFormat(QDate(), QTextCharFormat());
        QTextCharFormat mark;
        mark.setBackground(QColor("#B0479E"));
        mark.setForeground(Qt::white);
        for (const auto& [date, text] : planner.notes)
            calendar->setDateTextFormat(QDate::fromString(qs(date), Qt::ISODate), mark);
        const QString today = QDate::currentDate().toString(Qt::ISODate);
        const QString soon = QDate::currentDate().addDays(3).toString(Qt::ISODate);
        QStringList urgent;
        for (const auto& t : planner.tasks) {
            const QString due = qs(t->due());
            calendar->setDateTextFormat(QDate::fromString(due, Qt::ISODate), mark);
            if (!t->done() && due <= soon)
                urgent << (due < today ? "OVERDUE: " : due == today ? "TODAY: " : "SOON: ") + qs(t->title());
        }
        if (!planner.note(today.toStdString()).empty())
            urgent << "Today's note: " + qs(planner.note(today.toStdString())).simplified();
        focus->setText(urgent.isEmpty() ? "Your focus: nothing due in the next 3 days." : "Your focus\n" + urgent.join("\n"));

        status->setText(QString("Level %1   |   %2 XP   |   Badge: %3")
                            .arg(planner.level()).arg(planner.totalXp()).arg(qs(planner.badge())));
        showDay();
    };

    // EXCEPTION HANDLING: every change is checked, saved and redrawn here
    auto attempt = [&](auto action) {
        try {
            action();
            planner.save(path);
        } catch (const std::exception& e) {
            QMessageBox::warning(&window, "Planura", e.what());
        }
        refresh();
    };
    auto selectedRow = [&] {
        if (list->currentRow() < 0) throw std::invalid_argument("Select a task first");
        return list->currentRow();
    };
    auto ask = [&](const QString& prompt) {  // empty string means cancelled
        return QInputDialog::getText(&window, "Planura", prompt).trimmed().toStdString();
    };

    QObject::connect(calendar, &QCalendarWidget::selectionChanged, [&] {
        dateEdit->setDate(calendar->selectedDate());
        showDay();
    });
    QObject::connect(noteButton, &QPushButton::clicked, [&] {
        attempt([&] { planner.setNote(selectedDay(), noteEdit->toPlainText().toStdString()); });
    });
    QObject::connect(subjectButton, &QPushButton::clicked, [&] {
        const std::string name = ask("New subject (for example Physics):");
        if (name.empty()) return;
        attempt([&] { planner.addSubject(name); });
        subjectBox->setCurrentText(qs(name));
    });
    QObject::connect(addButton, &QPushButton::clicked, [&] {
        attempt([&] {
            planner.addTask(titleEdit->text().trimmed().toStdString(), subjectBox->currentText().toStdString(),
                            dateEdit->date().toString(Qt::ISODate).toStdString());
            titleEdit->clear();
        });
    });
    QObject::connect(doneButton, &QPushButton::clicked, [&] {
        attempt([&] { planner.completeTask(selectedRow()); });
    });
    QObject::connect(deleteButton, &QPushButton::clicked, [&] {
        attempt([&] { planner.removeTask(selectedRow()); });
    });
    QObject::connect(cardAddButton, &QPushButton::clicked, [&] {
        Card c;
        c.subject = subjectBox->currentText().toStdString();
        if ((c.question = ask("Question for " + qs(c.subject) + ":")).empty()) return;
        if ((c.answer = ask("Correct answer:")).empty()) return;
        if ((c.wrong1 = ask("A wrong answer:")).empty()) return;
        if ((c.wrong2 = ask("Another wrong answer:")).empty()) return;
        attempt([&] { planner.addCard(c); });
    });
    QObject::connect(quizButton, &QPushButton::clicked, [&] {
        const std::string subject = subjectBox->currentText().toStdString();
        std::vector<Question> pool;
        const int built = planner.indexOf(subject);
        if (built < static_cast<int>(QUESTIONS.size())) pool = QUESTIONS[built];
        for (const auto& c : planner.cards)
            if (c.subject == subject)
                pool.push_back({qs(c.question), {qs(c.answer), qs(c.wrong1), qs(c.wrong2)}, qs(c.answer)});
        if (pool.empty()) {
            QMessageBox::information(&window, "Quiz", "Add your own question for this subject first.");
            return;
        }
        std::mt19937 random(std::random_device{}());
        std::shuffle(pool.begin(), pool.end(), random);
        if (pool.size() > 3) pool.resize(3);
        int correct = 0;
        for (Question q : pool) {
            std::shuffle(q.choices.begin(), q.choices.end(), random);
            bool ok = false;
            const QString pick = QInputDialog::getItem(&window, "Quiz", q.text, q.choices, 0, false, &ok);
            if (!ok) return;  // user cancelled
            if (pick == q.answer) ++correct;
        }
        attempt([&] { planner.recordQuiz(subject, correct); });
        QMessageBox::information(&window, "Quiz", QString("You got %1 of %2").arg(correct).arg(pool.size()));
    });
    QObject::connect(linkButton, &QPushButton::clicked, [&] {
        const std::string name = ask("Name (for example Brightspace):");
        if (name.empty()) return;
        const std::string url = ask("Web address:");
        if (url.empty()) return;
        attempt([&] { planner.addLink(name, url); });
    });
    QObject::connect(openButton, &QPushButton::clicked, [&] {
        const int row = linkList->currentRow();
        if (row < 0) return;
        const QUrl url = QUrl::fromUserInput(qs(planner.links.at(row).url));
        if (url.scheme() == "http" || url.scheme() == "https") QDesktopServices::openUrl(url);
    });
    QObject::connect(cardButton, &QPushButton::clicked, [&] {
        const std::string name = ask("Your name:");
        if (name.empty()) return;
        const IdCard card(name, &planner);
        QMessageBox box(QMessageBox::NoIcon, "ID card", qs(card.text()), QMessageBox::Ok, &window);
        box.setTextFormat(Qt::PlainText);
        box.exec();
    });

    QObject::connect(themeButton, &QPushButton::clicked, [&] {
        const bool light = !settings.value("light", false).toBool();
        settings.setValue("light", light);
        applyTheme(light);
        refresh();
    });

    refresh();
    window.show();
    return app.exec();
}
