#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <algorithm>
#include <limits>

using namespace std;

// -----------------------------
// Helpers
// -----------------------------
static inline string toLowerCopy(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c){ return (char)tolower(c); });
    return s;
}

static inline void clearBadInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

static inline int readInt(const string& prompt, int minV, int maxV) {
    while (true) {
        cout << prompt;
        int x;
        if (cin >> x) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (x >= minV && x <= maxV) return x;
        } else {
            clearBadInput();
        }
        cout << "Invalid input. Please enter a number between " << minV << " and " << maxV << ".\n";
    }
}

static inline string readLine(const string& prompt) {
    cout << prompt;
    string s;
    getline(cin, s);
    return s;
}

// -----------------------------
// Book (Base class) + derived types
// Demonstrates inheritance + polymorphism
// -----------------------------
enum class BookStatus { Available, Borrowed, Reserved };

class Book {
private:
    int id_;
    string title_;
    string author_;
    BookStatus status_ = BookStatus::Available;

    // Borrowing & reservation state
    string borrowedBy_;           // member username
    int dueDay_ = -1;             // simulated day count, -1 means none

    string reservedBy_;           // member username
    int reservationStartDay_ = -1;// when reserve placed

public:
    Book(int id, string title, string author)
        : id_(id), title_(std::move(title)), author_(std::move(author)) {}

    virtual ~Book() = default;

    // Polymorphic interface
    virtual int loanDays() const = 0;
    virtual string type() const = 0;

    // Encapsulated getters
    int id() const { return id_; }
    const string& title() const { return title_; }
    const string& author() const { return author_; }
    BookStatus status() const { return status_; }
    const string& borrowedBy() const { return borrowedBy_; }
    int dueDay() const { return dueDay_; }
    const string& reservedBy() const { return reservedBy_; }
    int reservationStartDay() const { return reservationStartDay_; }

    static string statusToString(BookStatus st) {
        switch (st) {
            case BookStatus::Available: return "Available";
            case BookStatus::Borrowed:  return "Borrowed";
            case BookStatus::Reserved:  return "Reserved";
        }
        return "Unknown";
    }

    // Business operations
    bool canBorrow(const string& memberUser, int currentDay) const {
        if (status_ == BookStatus::Available) return true;

        // If reserved, only reserver can borrow
        if (status_ == BookStatus::Reserved && reservedBy_ == memberUser) return true;

        return false;
    }

    bool borrow(const string& memberUser, int currentDay) {
        if (!canBorrow(memberUser, currentDay)) return false;

        status_ = BookStatus::Borrowed;
        borrowedBy_ = memberUser;
        dueDay_ = currentDay + loanDays();

        // If it was reserved by this member, clear reservation
        if (reservedBy_ == memberUser) {
            reservedBy_.clear();
            reservationStartDay_ = -1;
        }
        return true;
    }

    bool canReturn(const string& memberUser) const {
        return status_ == BookStatus::Borrowed && borrowedBy_ == memberUser;
    }

    bool giveBack(const string& memberUser) {
        if (!canReturn(memberUser)) return false;

        // if someone reserved it (should not happen while borrowed unless we allow it),
        // keep it reserved; otherwise available
        borrowedBy_.clear();
        dueDay_ = -1;

        if (!reservedBy_.empty()) {
            status_ = BookStatus::Reserved;
        } else {
            status_ = BookStatus::Available;
        }
        return true;
    }

    bool canReserve(const string& memberUser) const {
        // reserve only if currently borrowed by someone else OR already reserved by someone else?
        // We'll allow reserve only when Borrowed (common library rule).
        if (status_ != BookStatus::Borrowed) return false;
        if (borrowedBy_ == memberUser) return false;
        if (!reservedBy_.empty()) return false; // only one active reservation in this simple model
        return true;
    }

    bool reserve(const string& memberUser, int currentDay) {
        if (!canReserve(memberUser)) return false;
        reservedBy_ = memberUser;
        reservationStartDay_ = currentDay;
        // status stays Borrowed while borrowed; reservation is queued
        return true;
    }

    // Called by system when day advances to expire reservations
    // Rule: reservations expire after 3 days if not collected.
    // In this model, "collected" means: if book becomes available/reserved and reserver doesn't borrow within 3 days.
    void expireReservationIfNeeded(int currentDay) {
        // Only expire if book is not borrowed and is reserved (ready to collect)
        if (status_ == BookStatus::Reserved && !reservedBy_.empty() && reservationStartDay_ >= 0) {
            int age = currentDay - reservationStartDay_;
            if (age >= 3) {
                reservedBy_.clear();
                reservationStartDay_ = -1;
                status_ = BookStatus::Available;
            }
        }
    }

    // Called when a borrowed book becomes returned; if reservedBy exists, book becomes Reserved (ready for pickup)
    void updateStatusAfterReturn(int currentDay) {
        (void)currentDay;
        if (!reservedBy_.empty()) status_ = BookStatus::Reserved;
        else status_ = BookStatus::Available;
    }

    bool isOverdue(int currentDay) const {
        return status_ == BookStatus::Borrowed && dueDay_ >= 0 && currentDay > dueDay_;
    }

    void printSummary(int currentDay) const {
        cout << "[" << id_ << "] " << title_ << " by " << author_
             << " (" << type() << ")"
             << " | Status: " << statusToString(status_);

        if (status_ == BookStatus::Borrowed) {
            cout << " | Borrowed by: " << borrowedBy_
                 << " | Due day: " << dueDay_;
            if (isOverdue(currentDay)) cout << " | OVERDUE";
        }
        if (!reservedBy_.empty()) {
            cout << " | Reserved by: " << reservedBy_;
            if (status_ == BookStatus::Reserved && reservationStartDay_ >= 0) {
                cout << " | Reservation start day: " << reservationStartDay_;
            }
        }
        cout << "\n";
    }

protected:
    // Protected setter for derived classes if needed later (kept minimal)
    void setStatus(BookStatus st) { status_ = st; }
};

// Derived book: PrintedBook
class PrintedBook : public Book {
private:
    // Example of extra attribute
    int pages_;

public:
    PrintedBook(int id, string title, string author, int pages)
        : Book(id, std::move(title), std::move(author)), pages_(pages) {}

    int loanDays() const override { return 14; } // 2 weeks
    string type() const override { return "PrintedBook"; }

    int pages() const { return pages_; }
};

// Derived book: EBook
class EBook : public Book {
private:
    double fileSizeMB_;

public:
    EBook(int id, string title, string author, double fileSizeMB)
        : Book(id, std::move(title), std::move(author)), fileSizeMB_(fileSizeMB) {}

    int loanDays() const override { return 7; } // 1 week
    string type() const override { return "EBook"; }

    double fileSizeMB() const { return fileSizeMB_; }
};

// -----------------------------
// User roles: Member and Librarian
// -----------------------------
class Member {
private:
    string username_;
    string password_;
    vector<int> borrowedBookIds_;

public:
    Member() = default;
    Member(string u, string p) : username_(std::move(u)), password_(std::move(p)) {}

    const string& username() const { return username_; }

    bool checkPassword(const string& p) const { return p == password_; }

    bool canBorrowMore() const { return (int)borrowedBookIds_.size() < 5; }

    const vector<int>& borrowedBooks() const { return borrowedBookIds_; }

    void addBorrowed(int bookId) { borrowedBookIds_.push_back(bookId); }

    bool removeBorrowed(int bookId) {
        auto it = find(borrowedBookIds_.begin(), borrowedBookIds_.end(), bookId);
        if (it == borrowedBookIds_.end()) return false;
        borrowedBookIds_.erase(it);
        return true;
    }

    void printBorrowed() const {
        cout << "Borrowed books count: " << borrowedBookIds_.size() << "/5\n";
        if (borrowedBookIds_.empty()) {
            cout << "No borrowed books.\n";
            return;
        }
        cout << "Borrowed Book IDs: ";
        for (int id : borrowedBookIds_) cout << id << " ";
        cout << "\n";
    }
};

class Librarian {
private:
    string username_;
    string password_;
public:
    Librarian() = default;
    Librarian(string u, string p) : username_(std::move(u)), password_(std::move(p)) {}

    const string& username() const { return username_; }
    bool checkPassword(const string& p) const { return p == password_; }
};

// -----------------------------
// LibrarySystem: manages everything
// -----------------------------
class LibrarySystem {
private:
    int currentDay_ = 0;
    int nextBookId_ = 1001;

    vector<unique_ptr<Book>> books_;
    unordered_map<string, Member> members_;
    unordered_map<string, Librarian> librarians_;

    Book* findBookById(int id) {
        for (auto& b : books_) if (b->id() == id) return b.get();
        return nullptr;
    }

    const Book* findBookByIdConst(int id) const {
        for (auto& b : books_) if (b->id() == id) return b.get();
        return nullptr;
    }

    vector<Book*> searchBooks(const string& q) {
        string needle = toLowerCopy(q);
        vector<Book*> result;
        for (auto& b : books_) {
            string t = toLowerCopy(b->title());
            string a = toLowerCopy(b->author());
            if (t.find(needle) != string::npos || a.find(needle) != string::npos) {
                result.push_back(b.get());
            }
        }
        return result;
    }

    void expireReservations() {
        for (auto& b : books_) {
            b->expireReservationIfNeeded(currentDay_);
        }
    }

public:
    LibrarySystem() {
        // Seed some users
        members_.emplace("alice", Member("alice", "1234"));
        members_.emplace("bob",   Member("bob",   "1234"));
        librarians_.emplace("lib", Librarian("lib", "admin"));

        // Seed some books (polymorphic storage)
        books_.push_back(make_unique<PrintedBook>(nextBookId_++, "Clean Code", "Robert C. Martin", 464));
        books_.push_back(make_unique<PrintedBook>(nextBookId_++, "The Pragmatic Programmer", "Andrew Hunt", 352));
        books_.push_back(make_unique<EBook>(nextBookId_++, "C++ Primer", "Stanley B. Lippman", 8.5));
        books_.push_back(make_unique<EBook>(nextBookId_++, "Design Patterns", "Erich Gamma", 12.2));
    }

    int currentDay() const { return currentDay_; }

    // -------- Member actions --------
    void memberMenu(Member& m) {
        while (true) {
            expireReservations();

            cout << "\n=== MEMBER MENU (Day " << currentDay_ << ") ===\n";
            cout << "Logged in as: " << m.username() << "\n";
            cout << "1) Search books\n";
            cout << "2) Borrow book\n";
            cout << "3) Return book\n";
            cout << "4) Reserve book (only if currently borrowed)\n";
            cout << "5) View my borrowed list\n";
            cout << "6) Advance day (simulation)\n";
            cout << "0) Logout\n";

            int choice = readInt("Choose: ", 0, 6);
            if (choice == 0) break;

            if (choice == 1) {
                string q = readLine("Enter title/author keyword: ");
                auto results = searchBooks(q);
                if (results.empty()) {
                    cout << "No matches.\n";
                } else {
                    cout << "Results:\n";
                    for (auto* b : results) b->printSummary(currentDay_);
                }
            }
            else if (choice == 2) {
                if (!m.canBorrowMore()) {
                    cout << "Borrow limit reached (5 books). Return something first.\n";
                    continue;
                }
                int id = readInt("Enter Book ID to borrow: ", 1, 10000000);
                Book* b = findBookById(id);
                if (!b) { cout << "Book not found.\n"; continue; }

                // If the book is Reserved and reservedBy is this member, they can borrow it.
                if (b->status() == BookStatus::Reserved && b->reservedBy() != m.username()) {
                    cout << "Book is reserved by someone else.\n";
                    continue;
                }

                if (b->borrow(m.username(), currentDay_)) {
                    m.addBorrowed(id);
                    cout << "Borrow successful. Due day: " << b->dueDay()
                         << " (Loan length " << b->loanDays() << " days)\n";
                } else {
                    cout << "Borrow failed. Book may be unavailable or reserved by someone else.\n";
                }
            }
            else if (choice == 3) {
                int id = readInt("Enter Book ID to return: ", 1, 10000000);
                Book* b = findBookById(id);
                if (!b) { cout << "Book not found.\n"; continue; }

                if (!b->canReturn(m.username())) {
                    cout << "Return failed. You are not the borrower of this book.\n";
                    continue;
                }

                bool removed = m.removeBorrowed(id);
                (void)removed; // should be true if system consistent

                if (b->giveBack(m.username())) {
                    b->updateStatusAfterReturn(currentDay_);
                    cout << "Returned successfully.\n";
                    if (b->status() == BookStatus::Reserved) {
                        cout << "This book is now RESERVED for " << b->reservedBy()
                             << " (they must borrow within 3 days).\n";
                    }
                } else {
                    cout << "Return failed.\n";
                }
            }
            else if (choice == 4) {
                int id = readInt("Enter Book ID to reserve: ", 1, 10000000);
                Book* b = findBookById(id);
                if (!b) { cout << "Book not found.\n"; continue; }

                if (b->reserve(m.username(), currentDay_)) {
                    cout << "Reservation placed. When the book is returned, it will be held for you.\n";
                } else {
                    cout << "Reservation failed. Book must be borrowed by someone else, and not already reserved.\n";
                }
            }
            else if (choice == 5) {
                m.printBorrowed();
                // Also show details
                for (int id : m.borrowedBooks()) {
                    const Book* b = findBookByIdConst(id);
                    if (b) b->printSummary(currentDay_);
                }
            }
            else if (choice == 6) {
                currentDay_++;
                expireReservations();
                cout << "Day advanced to " << currentDay_ << ".\n";
            }
        }
    }

    // -------- Librarian actions --------
    void librarianMenu(Librarian& l) {
        while (true) {
            expireReservations();

            cout << "\n=== LIBRARIAN MENU (Day " << currentDay_ << ") ===\n";
            cout << "Logged in as: " << l.username() << "\n";
            cout << "1) List all books\n";
            cout << "2) Add Printed Book\n";
            cout << "3) Add EBook\n";
            cout << "4) Remove book by ID\n";
            cout << "5) Report: Overdue books\n";
            cout << "6) Advance day (simulation)\n";
            cout << "0) Logout\n";

            int choice = readInt("Choose: ", 0, 6);
            if (choice == 0) break;

            if (choice == 1) {
                if (books_.empty()) {
                    cout << "No books in system.\n";
                } else {
                    for (auto& b : books_) b->printSummary(currentDay_);
                }
            }
            else if (choice == 2) {
                string title = readLine("Title: ");
                string author = readLine("Author: ");
                int pages = readInt("Pages: ", 1, 50000);
                books_.push_back(make_unique<PrintedBook>(nextBookId_++, title, author, pages));
                cout << "Printed book added.\n";
            }
            else if (choice == 3) {
                string title = readLine("Title: ");
                string author = readLine("Author: ");
                cout << "File size (MB): ";
                double mb;
                while (!(cin >> mb) || mb <= 0) {
                    clearBadInput();
                    cout << "Invalid. Enter a positive number: ";
                }
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                books_.push_back(make_unique<EBook>(nextBookId_++, title, author, mb));
                cout << "EBook added.\n";
            }
            else if (choice == 4) {
                int id = readInt("Enter Book ID to remove: ", 1, 10000000);
                auto it = remove_if(books_.begin(), books_.end(),
                                    [&](const unique_ptr<Book>& b){ return b->id() == id; });
                if (it != books_.end()) {
                    books_.erase(it, books_.end());
                    cout << "Book removed.\n";
                } else {
                    cout << "Book not found.\n";
                }
            }
            else if (choice == 5) {
                bool any = false;
                for (auto& b : books_) {
                    if (b->isOverdue(currentDay_)) {
                        b->printSummary(currentDay_);
                        any = true;
                    }
                }
                if (!any) cout << "No overdue books.\n";
            }
            else if (choice == 6) {
                currentDay_++;
                expireReservations();
                cout << "Day advanced to " << currentDay_ << ".\n";
            }
        }
    }

    // -------- Authentication / main flow --------
    void run() {
        while (true) {
            expireReservations();

            cout << "\n====== SMART LIBRARY MANAGEMENT SYSTEM (SLMS) ======\n";
            cout << "Day " << currentDay_ << "\n";
            cout << "1) Login as Member\n";
            cout << "2) Login as Librarian\n";
            cout << "3) Demo info (default accounts)\n";
            cout << "0) Exit\n";

            int choice = readInt("Choose: ", 0, 3);
            if (choice == 0) {
                cout << "Goodbye!\n";
                break;
            }
            if (choice == 3) {
                cout << "Default accounts:\n";
                cout << "Members: alice/1234, bob/1234\n";
                cout << "Librarian: lib/admin\n";
                continue;
            }

            string user = readLine("Username: ");
            string pass = readLine("Password: ");

            if (choice == 1) {
                auto it = members_.find(user);
                if (it == members_.end() || !it->second.checkPassword(pass)) {
                    cout << "Invalid member credentials.\n";
                } else {
                    memberMenu(it->second);
                }
            } else if (choice == 2) {
                auto it = librarians_.find(user);
                if (it == librarians_.end() || !it->second.checkPassword(pass)) {
                    cout << "Invalid librarian credentials.\n";
                } else {
                    librarianMenu(it->second);
                }
            }
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    LibrarySystem slms;
    slms.run();
    return 0;
}