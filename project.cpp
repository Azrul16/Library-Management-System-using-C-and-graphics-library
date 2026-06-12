#include <graphics.h>
#include <conio.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>

using namespace std;

const int WINDOW_WIDTH = 1360;
const int WINDOW_HEIGHT = 768;
const int SIDEBAR_WIDTH = 238;
const int ROWS_PER_PAGE = 9;
const char *DATA_FILE = "books.dat";
const char *REPORT_FILE = "library_report.csv";

enum FilterMode {
    FILTER_ALL,
    FILTER_AVAILABLE,
    FILTER_ISSUED,
    FILTER_OVERDUE
};

enum SortMode {
    SORT_ID,
    SORT_TITLE,
    SORT_AUTHOR
};

enum IconType {
    ICON_ADD,
    ICON_EDIT,
    ICON_ISSUE,
    ICON_RETURN,
    ICON_SEARCH,
    ICON_DELETE,
    ICON_FILTER,
    ICON_SORT,
    ICON_EXPORT,
    ICON_EXIT
};

struct Book {
    int id;
    string title;
    string author;
    string borrower;
    bool issued;
    string category;
    int year;
    string shelf;
    string issueDate;
    string dueDate;
};

struct Button {
    int left;
    int top;
    int right;
    int bottom;
    string label;
    int color;
    int icon;
};

vector<Book> books;
string notice = "Welcome. Click a row to select a book, or choose an action.";
int noticeColor = DARKGRAY;
string searchTerm;
int pageNumber = 0;
int selectedBookId = -1;
int filterMode = FILTER_ALL;
int sortMode = SORT_ID;

string trim(const string &value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

string lowerCase(string value) {
    for (size_t i = 0; i < value.size(); ++i) {
        value[i] = static_cast<char>(tolower(static_cast<unsigned char>(value[i])));
    }
    return value;
}

string numberText(int value) {
    ostringstream output;
    output << value;
    return output.str();
}

string dateText(time_t value) {
    struct tm *date = localtime(&value);
    char buffer[16];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d", date);
    return buffer;
}

string todayText() {
    return dateText(time(NULL));
}

string dueDateText(int days) {
    time_t due = time(NULL) + static_cast<time_t>(days) * 24 * 60 * 60;
    return dateText(due);
}

bool isOverdue(const Book &book) {
    return book.issued && !book.dueDate.empty() && book.dueDate < todayText();
}

int fontForSize(int size) {
    return size >= 2 ? BOLD_FONT : SANS_SERIF_FONT;
}

int fontScale(int size) {
    return size >= 3 ? 3 : (size == 2 ? 2 : 1);
}

void selectFont(int size) {
    settextstyle(fontForSize(size), HORIZ_DIR, fontScale(size));
}

string fitText(const string &value, int maxWidth, int size) {
    selectFont(size);
    if (textwidth(value.c_str()) <= maxWidth) return value;

    const string suffix = "...";
    string result = value;
    while (!result.empty() && textwidth((result + suffix).c_str()) > maxWidth) {
        result.erase(result.size() - 1);
    }
    return result.empty() ? "" : result + suffix;
}

void drawText(int x, int y, const string &text, int color, int size) {
    setcolor(color);
    setbkcolor(getpixel(x, y));
    selectFont(size);
    outtextxy(x, y, text.c_str());
}

void drawFittedText(int x, int y, int maxWidth, const string &text, int color, int size) {
    drawText(x, y, fitText(text, maxWidth, size), color, size);
}

void drawCenteredText(int left, int top, int right, int bottom,
                      const string &text, int color, int size) {
    setcolor(color);
    setbkcolor(getpixel(left + 3, top + 3));
    selectFont(size);
    string fitted = fitText(text, right - left - 8, size);
    int x = left + (right - left - textwidth(fitted.c_str())) / 2;
    int y = top + (bottom - top - textheight(fitted.c_str())) / 2;
    outtextxy(x, y, fitted.c_str());
}

void fillBox(int left, int top, int right, int bottom, int color) {
    setfillstyle(SOLID_FILL, color);
    bar(left, top, right, bottom);
}

void drawPanel(int left, int top, int right, int bottom, int fillColor, int borderColor) {
    fillBox(left, top, right, bottom, fillColor);
    setcolor(borderColor);
    rectangle(left, top, right, bottom);
}

void drawBookShape(int x, int y, int color, int scale) {
    setcolor(color);
    setfillstyle(SOLID_FILL, color);
    bar(x, y, x + 13 * scale, y + 18 * scale);
    setcolor(WHITE);
    line(x + 3 * scale, y, x + 3 * scale, y + 18 * scale);
    line(x + 6 * scale, y + 5 * scale, x + 11 * scale, y + 5 * scale);
}

void drawIcon(int type, int x, int y, int color) {
    setcolor(color);
    setlinestyle(SOLID_LINE, 0, 2);
    if (type == ICON_ADD) {
        rectangle(x - 8, y - 10, x + 8, y + 10);
        line(x, y - 5, x, y + 5);
        line(x - 5, y, x + 5, y);
    } else if (type == ICON_EDIT) {
        line(x - 8, y + 8, x + 6, y - 6);
        line(x - 5, y + 10, x + 9, y - 4);
        line(x - 8, y + 8, x - 5, y + 10);
    } else if (type == ICON_ISSUE) {
        circle(x, y - 6, 5);
        arc(x, y + 12, 25, 155, 12);
        line(x + 7, y + 2, x + 12, y + 2);
        line(x + 12, y + 2, x + 9, y - 1);
    } else if (type == ICON_RETURN) {
        arc(x, y, 40, 315, 10);
        line(x - 9, y - 5, x - 12, y);
        line(x - 12, y, x - 6, y);
    } else if (type == ICON_SEARCH) {
        circle(x - 3, y - 3, 7);
        line(x + 2, y + 2, x + 10, y + 10);
    } else if (type == ICON_DELETE) {
        rectangle(x - 7, y - 6, x + 7, y + 10);
        line(x - 10, y - 9, x + 10, y - 9);
        line(x - 4, y - 12, x + 4, y - 12);
    } else if (type == ICON_FILTER) {
        line(x - 10, y - 9, x + 10, y - 9);
        line(x - 10, y - 9, x - 2, y);
        line(x + 10, y - 9, x + 2, y);
        line(x - 2, y, x - 2, y + 9);
        line(x + 2, y, x + 2, y + 6);
    } else if (type == ICON_SORT) {
        line(x - 7, y - 10, x - 7, y + 10);
        line(x - 11, y + 6, x - 7, y + 10);
        line(x - 3, y + 6, x - 7, y + 10);
        line(x + 2, y - 7, x + 10, y - 7);
        line(x + 2, y, x + 7, y);
        line(x + 2, y + 7, x + 4, y + 7);
    } else if (type == ICON_EXPORT) {
        rectangle(x - 10, y - 8, x + 4, y + 10);
        line(x + 2, y, x + 11, y);
        line(x + 7, y - 4, x + 11, y);
        line(x + 7, y + 4, x + 11, y);
    } else if (type == ICON_EXIT) {
        rectangle(x - 10, y - 10, x + 4, y + 10);
        line(x - 2, y, x + 11, y);
        line(x + 7, y - 4, x + 11, y);
        line(x + 7, y + 4, x + 11, y);
    }
    setlinestyle(SOLID_LINE, 0, 1);
}

void drawButton(const Button &button) {
    drawPanel(button.left, button.top, button.right, button.bottom,
              button.color, button.color == LIGHTGRAY ? DARKGRAY : button.color);
    int textColor = button.color == LIGHTGRAY ? DARKGRAY : WHITE;
    if (button.right - button.left < 120) {
        drawCenteredText(button.left, button.top, button.right, button.bottom,
                         button.label, textColor, 1);
        return;
    }
    fillBox(button.left + 1, button.top + 1, button.left + 43, button.bottom - 1,
            button.color == LIGHTGRAY ? WHITE : DARKGRAY);
    drawIcon(button.icon, button.left + 22, (button.top + button.bottom) / 2,
             button.color == LIGHTGRAY ? DARKGRAY : WHITE);
    drawFittedText(button.left + 54, button.top + 15,
                   button.right - button.left - 61, button.label, textColor, 1);
}

bool contains(const Button &button, int x, int y) {
    return x >= button.left && x <= button.right && y >= button.top && y <= button.bottom;
}

int findBook(int id) {
    for (size_t i = 0; i < books.size(); ++i) {
        if (books[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

vector<string> splitRecord(const string &line) {
    vector<string> fields;
    string field;
    stringstream input(line);
    while (getline(input, field, '|')) fields.push_back(field);
    if (!line.empty() && line[line.size() - 1] == '|') fields.push_back("");
    return fields;
}

void saveBooks() {
    ofstream file(DATA_FILE);
    for (size_t i = 0; i < books.size(); ++i) {
        file << books[i].id << '|'
             << books[i].title << '|'
             << books[i].author << '|'
             << (books[i].issued ? 1 : 0) << '|'
             << books[i].borrower << '|'
             << books[i].category << '|'
             << books[i].year << '|'
             << books[i].shelf << '|'
             << books[i].issueDate << '|'
             << books[i].dueDate << '\n';
    }
}

void loadBooks() {
    ifstream file(DATA_FILE);
    string line;
    while (getline(file, line)) {
        vector<string> fields = splitRecord(line);
        if (fields.size() < 5) continue;
        Book book;
        book.id = atoi(fields[0].c_str());
        book.title = fields[1];
        book.author = fields[2];
        book.issued = fields[3] == "1";
        book.borrower = fields[4];
        book.category = fields.size() > 5 && !fields[5].empty() ? fields[5] : "General";
        book.year = fields.size() > 6 ? atoi(fields[6].c_str()) : 0;
        book.shelf = fields.size() > 7 && !fields[7].empty() ? fields[7] : "Unassigned";
        book.issueDate = fields.size() > 8 ? fields[8] : "";
        book.dueDate = fields.size() > 9 ? fields[9] : "";
        if (book.id > 0) books.push_back(book);
    }
}

struct BookSorter {
    bool operator()(int left, int right) const {
        if (sortMode == SORT_TITLE) {
            string a = lowerCase(books[left].title);
            string b = lowerCase(books[right].title);
            if (a != b) return a < b;
        } else if (sortMode == SORT_AUTHOR) {
            string a = lowerCase(books[left].author);
            string b = lowerCase(books[right].author);
            if (a != b) return a < b;
        }
        return books[left].id < books[right].id;
    }
};

vector<int> visibleBooks() {
    vector<int> result;
    string query = lowerCase(trim(searchTerm));
    for (size_t i = 0; i < books.size(); ++i) {
        const Book &book = books[i];
        bool passesFilter = filterMode == FILTER_ALL ||
            (filterMode == FILTER_AVAILABLE && !book.issued) ||
            (filterMode == FILTER_ISSUED && book.issued) ||
            (filterMode == FILTER_OVERDUE && isOverdue(book));
        string searchable = numberText(book.id) + " " + book.title + " " + book.author + " " +
                            book.borrower + " " + book.category + " " + book.shelf;
        if (passesFilter &&
            (query.empty() || lowerCase(searchable).find(query) != string::npos)) {
            result.push_back(static_cast<int>(i));
        }
    }
    sort(result.begin(), result.end(), BookSorter());
    return result;
}

string filterName() {
    if (filterMode == FILTER_AVAILABLE) return "AVAILABLE";
    if (filterMode == FILTER_ISSUED) return "ISSUED";
    if (filterMode == FILTER_OVERDUE) return "OVERDUE";
    return "ALL BOOKS";
}

string sortName() {
    if (sortMode == SORT_TITLE) return "TITLE";
    if (sortMode == SORT_AUTHOR) return "AUTHOR";
    return "BOOK ID";
}

vector<Button> menuButtons() {
    vector<Button> buttons;
    const char *labels[] = {
        "ADD BOOK", "EDIT BOOK", "ISSUE BOOK", "RETURN BOOK", "SEARCH",
        "DELETE BOOK", "CHANGE FILTER", "CHANGE SORT", "EXPORT CSV", "EXIT"
    };
    const int colors[] = {
        BLUE, CYAN, GREEN, LIGHTBLUE, MAGENTA,
        RED, BLUE, DARKGRAY, GREEN, RED
    };
    const int icons[] = {
        ICON_ADD, ICON_EDIT, ICON_ISSUE, ICON_RETURN, ICON_SEARCH,
        ICON_DELETE, ICON_FILTER, ICON_SORT, ICON_EXPORT, ICON_EXIT
    };
    for (int i = 0; i < 10; ++i) {
        Button button = {18, 105 + i * 56, 220, 151 + i * 56, labels[i], colors[i], icons[i]};
        buttons.push_back(button);
    }
    return buttons;
}

void drawStatCard(int left, int top, int right, int bottom, const string &label,
                  int value, int color, int iconType) {
    drawPanel(left, top, right, bottom, WHITE, LIGHTGRAY);
    setfillstyle(SOLID_FILL, color);
    fillellipse(left + 34, (top + bottom) / 2, 22, 22);
    drawIcon(iconType, left + 34, (top + bottom) / 2, WHITE);
    drawText(left + 68, top + 14, label, DARKGRAY, 1);
    drawText(left + 68, top + 35, numberText(value), color, 2);
}

void drawAvailabilityChart(int centerX, int centerY, int available, int issued) {
    int total = available + issued;
    setfillstyle(SOLID_FILL, LIGHTGRAY);
    pieslice(centerX, centerY, 0, 360, 27);
    if (total > 0) {
        int availableAngle = available * 360 / total;
        setfillstyle(SOLID_FILL, GREEN);
        pieslice(centerX, centerY, 0, availableAngle, 27);
        setfillstyle(SOLID_FILL, RED);
        pieslice(centerX, centerY, availableAngle, 360, 27);
    }
    setfillstyle(SOLID_FILL, WHITE);
    fillellipse(centerX, centerY, 12, 12);
}

void drawHeaderArtwork() {
    drawBookShape(1065, 17, LIGHTCYAN, 2);
    drawBookShape(1100, 13, CYAN, 2);
    drawBookShape(1135, 20, WHITE, 2);
    setcolor(LIGHTCYAN);
    arc(1195, 39, 20, 160, 31);
    line(1166, 29, 1166, 55);
    line(1224, 29, 1224, 55);
}

void drawInterface() {
    fillBox(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, LIGHTGRAY);
    fillBox(0, 0, WINDOW_WIDTH, 78, BLUE);
    drawText(28, 16, "LIBRARY MANAGEMENT", WHITE, 3);
    drawText(31, 51, "Smart collection dashboard", LIGHTCYAN, 1);
    drawHeaderArtwork();
    drawText(1240, 31, "graphics.h", WHITE, 1);

    fillBox(0, 78, SIDEBAR_WIDTH, WINDOW_HEIGHT, DARKGRAY);
    drawText(18, 87, "CONTROL PANEL", WHITE, 1);
    vector<Button> buttons = menuButtons();
    for (size_t i = 0; i < buttons.size(); ++i) drawButton(buttons[i]);

    int available = 0;
    int issued = 0;
    int overdue = 0;
    for (size_t i = 0; i < books.size(); ++i) {
        if (books[i].issued) ++issued;
        else ++available;
        if (isOverdue(books[i])) ++overdue;
    }

    drawStatCard(258, 94, 478, 163, "TOTAL BOOKS", static_cast<int>(books.size()), BLUE, ICON_ADD);
    drawStatCard(492, 94, 712, 163, "AVAILABLE", available, GREEN, ICON_RETURN);
    drawStatCard(726, 94, 946, 163, "ISSUED", issued, MAGENTA, ICON_ISSUE);
    drawStatCard(960, 94, 1180, 163, "OVERDUE", overdue, RED, ICON_FILTER);
    drawPanel(1194, 94, 1340, 163, WHITE, LIGHTGRAY);
    drawAvailabilityChart(1232, 129, available, issued);
    drawText(1270, 110, "LIVE", DARKGRAY, 1);
    drawText(1270, 132, "STATUS", BLUE, 1);

    drawText(260, 176, "FILTER: " + filterName(), BLUE, 1);
    drawText(475, 176, "SORT: " + sortName(), DARKGRAY, 1);
    if (!searchTerm.empty()) drawFittedText(680, 174, 390, "SEARCH: " + searchTerm, MAGENTA, 1);
    if (selectedBookId > 0) drawText(1120, 176, "SELECTED #" + numberText(selectedBookId), GREEN, 1);

    const int left = 258;
    const int top = 198;
    const int right = 1340;
    const int rowHeight = 48;
    fillBox(left, top, right, top + 39, DARKGRAY);
    drawText(left + 12, top + 14, "ID", WHITE, 1);
    drawText(left + 67, top + 14, "TITLE", WHITE, 1);
    drawText(left + 295, top + 14, "AUTHOR", WHITE, 1);
    drawText(left + 480, top + 14, "CATEGORY", WHITE, 1);
    drawText(left + 610, top + 14, "SHELF", WHITE, 1);
    drawText(left + 700, top + 14, "STATUS", WHITE, 1);
    drawText(left + 806, top + 14, "BORROWER / DUE DATE", WHITE, 1);

    vector<int> rows = visibleBooks();
    int totalPages = rows.empty() ? 1 : (static_cast<int>(rows.size()) + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;
    if (pageNumber >= totalPages) pageNumber = totalPages - 1;
    if (pageNumber < 0) pageNumber = 0;
    int first = pageNumber * ROWS_PER_PAGE;
    int last = min(first + ROWS_PER_PAGE, static_cast<int>(rows.size()));

    for (int row = first; row < last; ++row) {
        const Book &book = books[rows[row]];
        int y = top + 40 + (row - first) * rowHeight;
        int background = book.id == selectedBookId ? LIGHTCYAN :
                         ((row - first) % 2 == 0 ? WHITE : LIGHTGRAY);
        fillBox(left, y, right, y + rowHeight - 2, background);
        setcolor(book.id == selectedBookId ? BLUE : LIGHTGRAY);
        rectangle(left, y, right, y + rowHeight - 2);
        drawBookShape(left + 10, y + 13, book.issued ? RED : BLUE, 1);
        drawText(left + 31, y + 17, numberText(book.id), BLACK, 1);
        drawFittedText(left + 67, y + 7, 215, book.title, BLACK, 1);
        drawText(left + 67, y + 27, book.year > 0 ? numberText(book.year) : "Year N/A", DARKGRAY, 1);
        drawFittedText(left + 295, y + 15, 172, book.author, BLACK, 1);
        drawFittedText(left + 480, y + 15, 117, book.category, BLACK, 1);
        drawFittedText(left + 610, y + 15, 75, book.shelf, BLACK, 1);

        int badgeColor = isOverdue(book) ? RED : (book.issued ? MAGENTA : GREEN);
        fillBox(left + 697, y + 10, left + 788, y + 36, badgeColor);
        drawCenteredText(left + 697, y + 10, left + 788, y + 36,
                         isOverdue(book) ? "OVERDUE" : (book.issued ? "ISSUED" : "AVAILABLE"),
                         WHITE, 1);
        if (book.issued) {
            drawFittedText(left + 806, y + 7, 258, book.borrower, BLACK, 1);
            drawText(left + 806, y + 29, "Due: " + (book.dueDate.empty() ? "Not set" : book.dueDate),
                     isOverdue(book) ? RED : DARKGRAY, 1);
        } else {
            drawText(left + 806, y + 17, "Ready for issue", GREEN, 1);
        }
    }

    if (rows.empty()) {
        setcolor(LIGHTGRAY);
        circle(750, 410, 45);
        drawIcon(ICON_SEARCH, 750, 410, DARKGRAY);
        drawText(655, 472, "No matching books found.", DARKGRAY, 1);
    }

    Button previous = {1050, 684, 1135, 718, "PREV", DARKGRAY, ICON_RETURN};
    Button next = {1255, 684, 1340, 718, "NEXT", DARKGRAY, ICON_ISSUE};
    drawButton(previous);
    drawButton(next);
    drawText(1146, 696, "PAGE " + numberText(pageNumber + 1) + " / " + numberText(totalPages),
             DARKGRAY, 1);

    drawPanel(258, 730, 1340, 758, WHITE, LIGHTGRAY);
    setfillstyle(SOLID_FILL, noticeColor);
    fillellipse(276, 744, 6, 6);
    drawFittedText(292, 738, 1032, notice, noticeColor, 1);
}

void renderFrame() {
    drawInterface();
    swapbuffers();
}

void drawInputDialog(const string &title, const string &prompt, const string &value) {
    const int left = 405;
    const int top = 245;
    const int right = 1090;
    const int bottom = 449;
    drawPanel(left + 8, top + 8, right + 8, bottom + 8, DARKGRAY, DARKGRAY);
    drawPanel(left, top, right, bottom, WHITE, BLUE);
    fillBox(left, top, right, top + 52, BLUE);
    drawIcon(ICON_EDIT, left + 28, top + 26, WHITE);
    drawFittedText(left + 53, top + 17, 605, title, WHITE, 1);
    drawFittedText(left + 28, top + 76, 625, prompt, DARKGRAY, 1);
    drawText(left + 28, bottom - 34,
             "ENTER: confirm     ESC: cancel     BACKSPACE: edit", DARKGRAY, 1);
    fillBox(left + 28, top + 105, right - 28, top + 148, LIGHTGRAY);
    setcolor(BLUE);
    rectangle(left + 28, top + 105, right - 28, top + 148);
    drawFittedText(left + 40, top + 117, right - left - 80, value + "_", BLACK, 1);
}

string inputDialog(const string &title, const string &prompt, int maxLength,
                   const string &initialValue) {
    string value = initialValue;
    while (true) {
        drawInterface();
        drawInputDialog(title, prompt, value);
        swapbuffers();
        int key = getch();
        if (key == 13) return trim(value);
        if (key == 27) return "";
        if (key == 8 && !value.empty()) value.erase(value.size() - 1);
        else if (key >= 32 && key <= 126 &&
                 static_cast<int>(value.size()) < maxLength && key != '|') {
            value += static_cast<char>(key);
        }
    }
}

string inputDialog(const string &title, const string &prompt, int maxLength) {
    return inputDialog(title, prompt, maxLength, "");
}

bool confirmDialog(const string &title, const string &message) {
    const int left = 475;
    const int top = 280;
    const int right = 1020;
    const int bottom = 430;
    drawInterface();
    drawPanel(left + 7, top + 7, right + 7, bottom + 7, DARKGRAY, DARKGRAY);
    drawPanel(left, top, right, bottom, WHITE, RED);
    fillBox(left, top, right, top + 45, RED);
    drawFittedText(left + 20, top + 14, 500, title, WHITE, 1);
    drawFittedText(left + 24, top + 69, 497, message, BLACK, 1);
    drawText(left + 24, top + 102, "Press Y to confirm or N / ESC to cancel.", DARKGRAY, 1);
    swapbuffers();
    while (true) {
        int key = getch();
        if (key == 'y' || key == 'Y') return true;
        if (key == 'n' || key == 'N' || key == 27) return false;
    }
}

int askBookId(const string &title) {
    string initial = selectedBookId > 0 ? numberText(selectedBookId) : "";
    string value = inputDialog(title, "Enter the numeric book ID:", 9, initial);
    if (value.empty()) return -1;
    for (size_t i = 0; i < value.size(); ++i) {
        if (!isdigit(static_cast<unsigned char>(value[i]))) return -1;
    }
    return atoi(value.c_str());
}

int parseYear(const string &value) {
    if (value.empty()) return 0;
    for (size_t i = 0; i < value.size(); ++i) {
        if (!isdigit(static_cast<unsigned char>(value[i]))) return -1;
    }
    int year = atoi(value.c_str());
    if (year < 1000 || year > 9999) return -1;
    return year;
}

void addBook() {
    int id = askBookId("ADD A NEW BOOK");
    if (id <= 0 || findBook(id) >= 0) {
        notice = id > 0 ? "A book with that ID already exists." : "Add cancelled or invalid ID.";
        noticeColor = RED;
        return;
    }
    string title = inputDialog("ADD A NEW BOOK", "Book title:", 55);
    string author = title.empty() ? "" : inputDialog("ADD A NEW BOOK", "Author name:", 45);
    string category = author.empty() ? "" : inputDialog("ADD A NEW BOOK", "Category (e.g. Science, Novel):", 30);
    string yearText = category.empty() ? "" : inputDialog("ADD A NEW BOOK", "Publication year (4 digits):", 4);
    string shelf = yearText.empty() ? "" : inputDialog("ADD A NEW BOOK", "Shelf / rack location:", 20);
    int year = parseYear(yearText);
    if (title.empty() || author.empty() || category.empty() || shelf.empty() || year < 0) {
        notice = "Add cancelled. All fields and a valid year are required.";
        noticeColor = RED;
        return;
    }
    Book book = {id, title, author, "", false, category, year, shelf, "", ""};
    books.push_back(book);
    saveBooks();
    searchTerm = "";
    filterMode = FILTER_ALL;
    selectedBookId = id;
    notice = "Book added successfully: " + title;
    noticeColor = GREEN;
}

void editBook() {
    int id = askBookId("EDIT BOOK DETAILS");
    int index = findBook(id);
    if (index < 0) {
        notice = "Book not found.";
        noticeColor = RED;
        return;
    }
    Book updated = books[index];
    string value = inputDialog("EDIT BOOK DETAILS", "Book title:", 55, updated.title);
    if (value.empty()) return;
    updated.title = value;
    value = inputDialog("EDIT BOOK DETAILS", "Author name:", 45, updated.author);
    if (value.empty()) return;
    updated.author = value;
    value = inputDialog("EDIT BOOK DETAILS", "Category:", 30, updated.category);
    if (value.empty()) return;
    updated.category = value;
    value = inputDialog("EDIT BOOK DETAILS", "Publication year:", 4,
                        updated.year > 0 ? numberText(updated.year) : "");
    int year = parseYear(value);
    if (year < 0) {
        notice = "Edit cancelled because the year is invalid.";
        noticeColor = RED;
        return;
    }
    updated.year = year;
    value = inputDialog("EDIT BOOK DETAILS", "Shelf / rack:", 20, updated.shelf);
    if (value.empty()) return;
    updated.shelf = value;
    books[index] = updated;
    saveBooks();
    selectedBookId = id;
    notice = "Book details updated successfully.";
    noticeColor = GREEN;
}

void issueBook() {
    int id = askBookId("ISSUE BOOK");
    int index = findBook(id);
    if (index < 0 || books[index].issued) {
        notice = index < 0 ? "Book not found." : "That book is already issued.";
        noticeColor = RED;
        return;
    }
    string borrower = inputDialog("ISSUE BOOK", "Borrower's full name:", 45);
    if (borrower.empty()) {
        notice = "Issue cancelled. A borrower name is required.";
        noticeColor = RED;
        return;
    }
    string daysText = inputDialog("ISSUE BOOK", "Loan period in days (default 14):", 3, "14");
    int days = atoi(daysText.c_str());
    if (days < 1 || days > 365) {
        notice = "Issue cancelled. Loan period must be 1 to 365 days.";
        noticeColor = RED;
        return;
    }
    books[index].issued = true;
    books[index].borrower = borrower;
    books[index].issueDate = todayText();
    books[index].dueDate = dueDateText(days);
    saveBooks();
    selectedBookId = id;
    notice = books[index].title + " issued until " + books[index].dueDate + ".";
    noticeColor = GREEN;
}

void returnBook() {
    int id = askBookId("RETURN BOOK");
    int index = findBook(id);
    if (index < 0 || !books[index].issued) {
        notice = index < 0 ? "Book not found." : "That book is already available.";
        noticeColor = RED;
        return;
    }
    if (!confirmDialog("CONFIRM RETURN", "Return " + books[index].title + " to the library?")) {
        notice = "Return cancelled.";
        noticeColor = DARKGRAY;
        return;
    }
    books[index].issued = false;
    books[index].borrower = "";
    books[index].issueDate = "";
    books[index].dueDate = "";
    saveBooks();
    selectedBookId = id;
    notice = "Book returned successfully.";
    noticeColor = GREEN;
}

void searchBooks() {
    searchTerm = inputDialog("SEARCH THE CATALOG",
        "ID, title, author, borrower, category, or shelf:", 55, searchTerm);
    pageNumber = 0;
    if (searchTerm.empty()) {
        notice = "Search cleared.";
        noticeColor = DARKGRAY;
    } else {
        notice = numberText(static_cast<int>(visibleBooks().size())) + " matching book(s) found.";
        noticeColor = BLUE;
    }
}

void deleteBook() {
    int id = askBookId("DELETE BOOK");
    int index = findBook(id);
    if (index < 0 || books[index].issued) {
        notice = index < 0 ? "Book not found." : "Return the book before deleting it.";
        noticeColor = RED;
        return;
    }
    if (!confirmDialog("CONFIRM DELETE", "Permanently delete " + books[index].title + "?")) {
        notice = "Delete cancelled.";
        noticeColor = DARKGRAY;
        return;
    }
    books.erase(books.begin() + index);
    saveBooks();
    selectedBookId = -1;
    notice = "Book deleted from the catalog.";
    noticeColor = GREEN;
}

string csvField(const string &value) {
    string result = "\"";
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '"') result += "\"\"";
        else result += value[i];
    }
    return result + "\"";
}

void exportReport() {
    ofstream file(REPORT_FILE);
    if (!file) {
        notice = "Could not create the CSV report.";
        noticeColor = RED;
        return;
    }
    file << "ID,Title,Author,Category,Year,Shelf,Status,Borrower,Issue Date,Due Date\n";
    for (size_t i = 0; i < books.size(); ++i) {
        const Book &book = books[i];
        file << book.id << ','
             << csvField(book.title) << ','
             << csvField(book.author) << ','
             << csvField(book.category) << ','
             << book.year << ','
             << csvField(book.shelf) << ','
             << csvField(isOverdue(book) ? "Overdue" : (book.issued ? "Issued" : "Available")) << ','
             << csvField(book.borrower) << ','
             << csvField(book.issueDate) << ','
             << csvField(book.dueDate) << '\n';
    }
    notice = "CSV report exported to library_report.csv.";
    noticeColor = GREEN;
}

void cycleFilter() {
    filterMode = (filterMode + 1) % 4;
    pageNumber = 0;
    notice = "Filter changed to " + filterName() + ".";
    noticeColor = BLUE;
}

void cycleSort() {
    sortMode = (sortMode + 1) % 3;
    pageNumber = 0;
    notice = "Books sorted by " + sortName() + ".";
    noticeColor = BLUE;
}

void selectTableRow(int x, int y) {
    if (x < 258 || x > 1340 || y < 238 || y >= 238 + ROWS_PER_PAGE * 48) return;
    vector<int> rows = visibleBooks();
    int visibleRow = (y - 238) / 48;
    int index = pageNumber * ROWS_PER_PAGE + visibleRow;
    if (index >= 0 && index < static_cast<int>(rows.size())) {
        selectedBookId = books[rows[index]].id;
        notice = "Selected: " + books[rows[index]].title + " (#" + numberText(selectedBookId) + ")";
        noticeColor = BLUE;
    }
}

int main() {
    initwindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Library Management System", 0, 0, true, true);
    setbkcolor(LIGHTGRAY);
    loadBooks();

    bool running = true;
    renderFrame();
    while (running) {
        if (ismouseclick(WM_LBUTTONDOWN)) {
            int x;
            int y;
            getmouseclick(WM_LBUTTONDOWN, x, y);
            vector<Button> buttons = menuButtons();
            for (size_t i = 0; i < buttons.size(); ++i) {
                if (!contains(buttons[i], x, y)) continue;
                if (i == 0) addBook();
                else if (i == 1) editBook();
                else if (i == 2) issueBook();
                else if (i == 3) returnBook();
                else if (i == 4) searchBooks();
                else if (i == 5) deleteBook();
                else if (i == 6) cycleFilter();
                else if (i == 7) cycleSort();
                else if (i == 8) exportReport();
                else if (i == 9) running = false;
            }

            selectTableRow(x, y);
            Button previous = {1050, 684, 1135, 718, "PREV", DARKGRAY, ICON_RETURN};
            Button next = {1255, 684, 1340, 718, "NEXT", DARKGRAY, ICON_ISSUE};
            if (contains(previous, x, y) && pageNumber > 0) --pageNumber;
            if (contains(next, x, y)) {
                int count = static_cast<int>(visibleBooks().size());
                int pages = count == 0 ? 1 : (count + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE;
                if (pageNumber + 1 < pages) ++pageNumber;
            }
            if (running) renderFrame();
        }
        delay(10);
    }

    saveBooks();
    closegraph();
    return 0;
}
