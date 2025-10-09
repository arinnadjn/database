#pragma once
#include <iostream>
#include <libpq-fe.h>
#include "Manage.h"
#include <windows.h>
#include <commctrl.h>

using namespace std;
struct Book {
    int ID;
    string title;
    string author;
    string section;
    string theme;
    string keywords;
    int year;
    string last_issue_date;
    int readers_count;
};

struct Magazine {
    int ID;
    string title;
    string author;
    string section;
    string theme;
    string keywords;
    int year;
    int issue;
    string last_issue_date;
    int readers_count;
};

struct Reader {
    int ID;
    string name;
    string phone;
};

struct IssueRecord {
    int ID;
    int reader_id;
    int book_id;
    int magazine_id;
    string issue_date;
    string return_date;
    bool returned;
};

struct QueueOrder {
    int ID;
    int reader_id;
    int book_id;
    int magazine_id;
    string order_date;
    bool completed;
};

// Прототипы функций
int Authorization(DatabaseManager& db, string strName, string strPhone);
void Reader_Menu(DatabaseManager& db, int readerId);
void Librarian_Menu(DatabaseManager& db);

void SearchLiterature(DatabaseManager& db, string section = "", string theme = "",
                      string author = "", string keyword = "", int startYear = 0, int endYear = 0);
void ShowReaderOrders(DatabaseManager& db, int readerId);
void MakeOrder(DatabaseManager& db, int readerId);
void ShowDebtors(DatabaseManager& db, int year = 0);
void ShowRating(DatabaseManager& db);
void AcceptReturn(DatabaseManager& db);
void ProcessQueue(DatabaseManager& db);
void ShowAllLiterature(DatabaseManager& db);
void ShowIssueRecords(DatabaseManager& db);
void ShowQueueOrders(DatabaseManager& db);
void IssueLiterature(DatabaseManager& db, bool isBook);
void ShowAllReaders(DatabaseManager& db);
int ShowTypeSelectionDialog(HWND parent);
void CreateManualSearchDialog(HWND parent, DatabaseManager& db, bool isLibrarian);
// Прототипы для оконных процедур
LRESULT CALLBACK ReaderMenuProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK LibrarianMenuProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void ShowResultsInWindow(const vector<vector<string>>& data, const string& title);
void ShowSearchDialog(HWND parent, DatabaseManager& db, int readerId = 0, bool isLibrarian = false);
void ShowMessage(const string& message, const string& title = "Информация");
string ShowInputDialogString(HWND parent, const wstring& title, const wstring& prompt);
int ShowInputDialog(HWND parent, const wstring& title, const wstring& prompt, bool isNumber);
// Объявления функций конвертации
string WStringToUTF8(const wstring& wstr);
wstring UTF8ToWString(const string& str);
