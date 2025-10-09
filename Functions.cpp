#include <iostream>
#include <string>
#include <libpq-fe.h>
#include <iomanip>
#include <windows.h>
#include <commctrl.h>
#include "Header.h"
// Ресурсы для диалогов выдачи и возврата
#define IDC_OK_BUTTON 3006
#define IDC_CANCEL_BTN 3007
using namespace std;
// Ресурсы для диалога поиска
#define IDC_SEARCH_TYPE 2001
#define IDC_SEARCH_TITLE 2002
#define IDC_SEARCH_START_YEAR 2007
#define IDC_SEARCH_END_YEAR 2008
#define IDC_SEARCH_BUTTON 2009
#define IDC_CANCEL_BUTTON 2010
#define IDC_SEARCH_METHOD 2011
// Глобальные переменные для диалога 
static wstring g_dialogPrompt;
static wstring g_dialogTitle;
static string g_dialogResult;
// Функции конвертации UTF-8 в Unicode
string WStringToUTF8(const wstring& wstr) {
    if (wstr.empty()) return "";
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), NULL, 0, NULL, NULL);
    string str(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &str[0], size_needed, NULL, NULL);
    return str;
}

wstring UTF8ToWString(const string& str) {
    if (str.empty()) return L"";
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), NULL, 0);
    wstring wstr(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), (int)str.size(), &wstr[0], size_needed);
    return wstr;
}
// Статическая оконная процедура
LRESULT CALLBACK InputDialogStringProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HWND hEdit;

    switch (msg) {
        case WM_CREATE: {
            HFONT hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            // Текст подсказки
            CreateWindowW(L"STATIC", g_dialogPrompt.c_str(), WS_CHILD | WS_VISIBLE,
                          10, 10, 280, 20, hwnd, NULL, NULL, NULL);

            // Поле ввода
            hEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                  10, 35, 280, 25, hwnd, NULL, NULL, NULL);

            // Кнопки
            CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          80, 70, 60, 30, hwnd, (HMENU)IDC_OK_BUTTON, NULL, NULL);
            CreateWindowW(L"BUTTON", L"Отмена", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          150, 70, 60, 30, hwnd, (HMENU)IDC_CANCEL_BTN, NULL, NULL);

            // Применяем шрифт
            EnumChildWindows(hwnd, [](HWND hwnd, LPARAM lParam) -> BOOL {
                SendMessageW(hwnd, WM_SETFONT, (WPARAM)lParam, TRUE);
                return TRUE;
            }, (LPARAM)hFont);

            SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)hFont);
            SetFocus(hEdit);
            break;
        }

        case WM_COMMAND: {
            switch (LOWORD(wParam)) {
                case IDC_OK_BUTTON: {
                    wchar_t buffer[256];
                    GetWindowTextW(hEdit, buffer, 256);
                    wstring inputText = buffer;

                    if (inputText.empty()) {
                        MessageBoxW(hwnd, L"Введите значение", L"Ошибка", MB_OK | MB_ICONWARNING);
                        break;
                    }

                    g_dialogResult = WStringToUTF8(inputText);
                    DestroyWindow(hwnd);
                    break;
                }

                case IDC_CANCEL_BTN:
                    g_dialogResult = "";
                    DestroyWindow(hwnd);
                    break;
            }
            break;
        }

        case WM_DESTROY: {
            HFONT hFont = (HFONT)GetWindowLongPtr(hwnd, GWLP_USERDATA);
            if (hFont) DeleteObject(hFont);
            PostQuitMessage(0);
            break;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

string ShowInputDialogString(HWND parent, const wstring& title, const wstring& prompt) {
    // Сохраняем параметры в глобальные переменные
    g_dialogPrompt = prompt;
    g_dialogTitle = title;
    g_dialogResult = "";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = InputDialogStringProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"InputDialogStringClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"InputDialogStringClass", title.c_str(),
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                                300, 150, parent, NULL, NULL, NULL);

    if (hwnd) {
        // Центрируем окно
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UnregisterClassW(L"InputDialogStringClass", GetModuleHandle(NULL));
    return g_dialogResult;
}
// Упрощенная версия диалога поиска
void ShowSearchDialog(HWND parent, DatabaseManager& db, int readerId, bool isLibrarian) {
    CreateManualSearchDialog(parent, db, isLibrarian);
}
void CreateManualSearchDialog(HWND parent, DatabaseManager& db, bool isLibrarian) {
    // Создаем окно для диалога поиска
    WNDCLASSW wc = {};
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        static DatabaseManager* db = nullptr;
        static HWND hComboType, hComboMethod, hEditQuery, hEditStartYear, hEditEndYear;

        switch (msg) {
            case WM_CREATE: {
                // Получаем данные
                auto* data = reinterpret_cast<std::pair<DatabaseManager*, bool>*>(
                        reinterpret_cast<LPCREATESTRUCT>(lParam)->lpCreateParams
                );
                if (data) db = data->first;

                HFONT hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

                int yPos = 10;

                // Метод поиска
                CreateWindowW(L"STATIC", L"Искать по:", WS_CHILD | WS_VISIBLE,
                              10, yPos, 120, 20, hwnd, NULL, NULL, NULL);
                hComboMethod = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                                             140, yPos, 200, 200, hwnd, (HMENU)IDC_SEARCH_METHOD, NULL, NULL);
                SendMessageW(hComboMethod, CB_ADDSTRING, 0, (LPARAM)L"По названию");
                SendMessageW(hComboMethod, CB_ADDSTRING, 0, (LPARAM)L"По автору");
                SendMessageW(hComboMethod, CB_ADDSTRING, 0, (LPARAM)L"По разделу");
                SendMessageW(hComboMethod, CB_ADDSTRING, 0, (LPARAM)L"По теме");
                SendMessageW(hComboMethod, CB_ADDSTRING, 0, (LPARAM)L"По ключевым словам");
                SendMessageW(hComboMethod, CB_SETCURSEL, 0, 0);
                yPos += 30;

                // Поисковый запрос
                CreateWindowW(L"STATIC", L"Поисковый запрос:", WS_CHILD | WS_VISIBLE,
                              10, yPos, 120, 20, hwnd, NULL, NULL, NULL);
                hEditQuery = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                           140, yPos, 200, 20, hwnd, (HMENU)IDC_SEARCH_TITLE, NULL, NULL);
                yPos += 30;

                // Тип литературы
                CreateWindowW(L"STATIC", L"Тип литературы:", WS_CHILD | WS_VISIBLE,
                              10, yPos, 120, 20, hwnd, NULL, NULL, NULL);
                hComboType = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
                                           140, yPos, 200, 200, hwnd, (HMENU)IDC_SEARCH_TYPE, NULL, NULL);
                SendMessageW(hComboType, CB_ADDSTRING, 0, (LPARAM)L"Все");
                SendMessageW(hComboType, CB_ADDSTRING, 0, (LPARAM)L"Книги");
                SendMessageW(hComboType, CB_ADDSTRING, 0, (LPARAM)L"Журналы");
                SendMessageW(hComboType, CB_SETCURSEL, 0, 0);
                yPos += 30;

                // Год издания
                CreateWindowW(L"STATIC", L"Год издания от:", WS_CHILD | WS_VISIBLE,
                              10, yPos, 120, 20, hwnd, NULL, NULL, NULL);
                hEditStartYear = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                                               140, yPos, 80, 20, hwnd, (HMENU)IDC_SEARCH_START_YEAR, NULL, NULL);
                CreateWindowW(L"STATIC", L"до:", WS_CHILD | WS_VISIBLE,
                              230, yPos, 20, 20, hwnd, NULL, NULL, NULL);
                hEditEndYear = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER,
                                             260, yPos, 80, 20, hwnd, (HMENU)IDC_SEARCH_END_YEAR, NULL, NULL);
                yPos += 40;

                // Кнопки
                CreateWindowW(L"BUTTON", L"Поиск", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              100, yPos, 80, 30, hwnd, (HMENU)IDC_SEARCH_BUTTON, NULL, NULL);
                CreateWindowW(L"BUTTON", L"Отмена", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              200, yPos, 80, 30, hwnd, (HMENU)IDC_CANCEL_BUTTON, NULL, NULL);

                // Применяем шрифт ко всем элементам
                EnumChildWindows(hwnd, [](HWND hwnd, LPARAM lParam) -> BOOL {
                    SendMessageW(hwnd, WM_SETFONT, (WPARAM)lParam, TRUE);
                    return TRUE;
                }, (LPARAM)hFont);

                SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)hFont);
                break;
            }

            case WM_COMMAND: {
                switch (LOWORD(wParam)) {
                    case IDC_SEARCH_BUTTON: {
                        wchar_t buffer[256];

                        // Получаем метод поиска
                        int methodIndex = SendMessageW(hComboMethod, CB_GETCURSEL, 0, 0);

                        // Получаем тип литературы
                        int typeIndex = SendMessageW(hComboType, CB_GETCURSEL, 0, 0);
                        string searchType;
                        if (typeIndex == 1) searchType = "book";
                        else if (typeIndex == 2) searchType = "magazine";

                        // Получаем поисковый запрос
                        GetWindowTextW(hEditQuery, buffer, 256);
                        string searchQuery = WStringToUTF8(buffer);

                        // Получаем годы
                        GetWindowTextW(hEditStartYear, buffer, 256);
                        string startYearStr = WStringToUTF8(buffer);
                        int startYear = startYearStr.empty() ? 0 : stoi(startYearStr);

                        GetWindowTextW(hEditEndYear, buffer, 256);
                        string endYearStr = WStringToUTF8(buffer);
                        int endYear = endYearStr.empty() ? 0 : stoi(endYearStr);

                        if (searchQuery.empty()) {
                            MessageBoxW(hwnd, L"Введите поисковый запрос", L"Ошибка", MB_OK | MB_ICONWARNING);
                            break;
                        }

                        // Выполняем поиск
                        if (db) {
                            string query;

                            if (searchType == "book") {
                                query = "SELECT 'Книга' as type, book_id as id, title, author, section, theme, year, keywords "
                                        "FROM books WHERE 1=1";
                            } else if (searchType == "magazine") {
                                query = "SELECT 'Журнал' as type, magazine_id as id, title, author, section, theme, year, keywords "
                                        "FROM magazines WHERE 1=1";
                            } else {
                                query = "SELECT 'Книга' as type, book_id as id, title, author, section, theme, year, keywords "
                                        "FROM books WHERE 1=1 "
                                        "UNION ALL "
                                        "SELECT 'Журнал' as type, magazine_id as id, title, author, section, theme, year, keywords "
                                        "FROM magazines WHERE 1=1";
                            }

                            // Добавляем условие поиска в зависимости от выбранного метода
                            string searchCondition;
                            string searchField;
                            switch (methodIndex) {
                                case 0: // По названию
                                    searchCondition = "title ILIKE '%" + searchQuery + "%'";
                                    searchField = "названию";
                                    break;
                                case 1: // По автору
                                    searchCondition = "author ILIKE '%" + searchQuery + "%'";
                                    searchField = "автору";
                                    break;
                                case 2: // По разделу
                                    searchCondition = "section ILIKE '%" + searchQuery + "%'";
                                    searchField = "разделу";
                                    break;
                                case 3: // По теме
                                    searchCondition = "theme ILIKE '%" + searchQuery + "%'";
                                    searchField = "теме";
                                    break;
                                case 4: // По ключевым словам
                                    searchCondition = "keywords ILIKE '%" + searchQuery + "%'";
                                    searchField = "ключевым словам";
                                    break;
                            }

                            // Добавляем условие поиска к запросу
                            if (searchType.empty() && query.find("UNION ALL") != string::npos) {
                                // Для объединенного запроса нужно добавить условия в обе части
                                size_t unionPos = query.find("UNION ALL");
                                string firstPart = query.substr(0, unionPos);
                                string secondPart = query.substr(unionPos);

                                firstPart += " AND " + searchCondition;
                                secondPart += " AND " + searchCondition;
                                query = firstPart + secondPart;
                            } else {
                                query += " AND " + searchCondition;
                            }

                            // Добавляем условия по году
                            if (startYear > 0) query += " AND year >= " + to_string(startYear);
                            if (endYear > 0) query += " AND year <= " + to_string(endYear);

                            if (searchType.empty()) {
                                query += " ORDER BY year DESC, type";
                            } else {
                                query += " ORDER BY year DESC";
                            }

                            auto results = db->executeQuery(query);

                            // Формируем заголовок для результатов
                            string resultTitle = "РЕЗУЛЬТАТЫ ПОИСКА: ";
                            resultTitle += "по " + searchField + " '" + searchQuery + "'";

                            if (typeIndex == 1) resultTitle += " (книги)";
                            else if (typeIndex == 2) resultTitle += " (журналы)";

                            if (startYear > 0 || endYear > 0) {
                                resultTitle += " за период ";
                                if (startYear > 0) resultTitle += to_string(startYear);
                                resultTitle += "-";
                                if (endYear > 0) resultTitle += to_string(endYear);
                            }

                            ShowResultsInWindow(results, resultTitle);

                            if (results.size() <= 1) {
                                MessageBoxW(hwnd, L"По вашему запросу ничего не найдено", L"Результаты поиска", MB_OK | MB_ICONINFORMATION);
                            }
                        }
                        break;
                    }

                    case IDC_CANCEL_BUTTON:
                        DestroyWindow(hwnd);
                        break;
                }
                break;
            }

            case WM_DESTROY: {
                HFONT hFont = (HFONT)GetWindowLongPtr(hwnd, GWLP_USERDATA);
                if (hFont) DeleteObject(hFont);
                PostQuitMessage(0);
                break;
            }
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    };

    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"SearchDialogClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    auto dialogData = std::make_pair(&db, isLibrarian);

    HWND hwnd = CreateWindowExW(0, L"SearchDialogClass", L"Поиск литературы",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                                400, 300, parent, NULL, NULL, &dialogData);

    if (hwnd) {
        // Центрируем окно
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UnregisterClassW(L"SearchDialogClass", GetModuleHandle(NULL));
}

// Вспомогательная функция для показа сообщений 
void ShowMessage(const string& message, const string& title) {
    wstring wmessage = UTF8ToWString(message);
    wstring wtitle = UTF8ToWString(title);
    MessageBoxW(NULL, wmessage.c_str(), wtitle.c_str(), MB_OK | MB_ICONINFORMATION);
}

// Глобальные переменные для передачи данных между функциями
static DatabaseManager* g_db = nullptr;
static int g_readerId = 0;
static HWND g_parentHwnd = nullptr;
// Функция авторизации
int Authorization(DatabaseManager& db, string strName, string strPhone) {
    // Проверка библиотекаря
    if (strName == "Librarian" && strPhone == "0000") {
        cout << "✓ Авторизация библиотекаря успешна" << endl;
        return 0;
    }

    // Поиск читателя в базе данных
    string query = "SELECT reader_id, name FROM readers WHERE name = '" +
                   strName + "' AND phone = '" + strPhone + "'";

    auto results = db.executeQuery(query);

    // results[0] - заголовки, results[1] и далее - данные
    if (results.size() > 1) {
        // Читатель найден
        cout << "✓ С возвращением, " << results[1][1] << "!" << endl;
        return stoi(results[1][0]);
    }
    else {
        // Читатель не найден - регистрируем нового
        cout << "Новый читатель: " << strName << endl;

        // Получаем максимальный ID
        string maxIdQuery = "SELECT COALESCE(MAX(reader_id), 0) FROM readers";
        auto maxIdResult = db.executeQuery(maxIdQuery);
        int newId = 1;

        if (maxIdResult.size() > 1) {
            newId = stoi(maxIdResult[1][0]) + 1;
        }

        // Регистрируем нового читателя
        string insertQuery = "INSERT INTO readers (reader_id, name, phone) VALUES (" +
                             to_string(newId) + ", '" + strName + "', '" + strPhone + "')";

        if (db.executeCommand(insertQuery)) {
            cout << " Новый читатель зарегистрирован: " << strName << " (ID: " << newId << ")" << endl;
            return newId;
        }
        else {
            cerr << " Ошибка регистрации нового читателя" << endl;
            return -1;
        }
    }
}
// Диалог выбора типа литературы
int ShowTypeSelectionDialog(HWND parent) {
    static int selectedType = 0; // 0 - не выбрано, 1 - книга, 2 - журнал

    WNDCLASSW wc = {};
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        static HFONT hFont;

        switch (msg) {
            case WM_CREATE: {
                hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

                // Заголовок
                CreateWindowW(L"STATIC", L"Выберите тип литературы:",
                              WS_CHILD | WS_VISIBLE,
                              20, 20, 250, 25, hwnd, NULL, NULL, NULL);

                // Кнопка "Книга"
                CreateWindowW(L"BUTTON", L" Книга",
                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              50, 60, 200, 40, hwnd, (HMENU)1, NULL, NULL);

                // Кнопка "Журнал"
                CreateWindowW(L"BUTTON", L" Журнал",
                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              50, 110, 200, 40, hwnd, (HMENU)2, NULL, NULL);

                // Кнопка "Отмена"
                CreateWindowW(L"BUTTON", L"Отмена",
                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              50, 170, 200, 30, hwnd, (HMENU)3, NULL, NULL);

                // Применяем шрифт ко всем элементам
                EnumChildWindows(hwnd, [](HWND hwnd, LPARAM lParam) -> BOOL {
                    SendMessageW(hwnd, WM_SETFONT, (WPARAM)lParam, TRUE);
                    return TRUE;
                }, (LPARAM)hFont);

                break;
            }

            case WM_COMMAND: {
                switch (LOWORD(wParam)) {
                    case 1: // Книга
                        selectedType = 1;
                        DestroyWindow(hwnd);
                        break;
                    case 2: // Журнал
                        selectedType = 2;
                        DestroyWindow(hwnd);
                        break;
                    case 3: // Отмена
                        selectedType = 0;
                        DestroyWindow(hwnd);
                        break;
                }
                break;
            }

            case WM_DESTROY: {
                if (hFont) DeleteObject(hFont);
                PostQuitMessage(0);
                break;
            }
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    };

    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"TypeSelectionDialog";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    selectedType = 0; // Сбрасываем выбор

    HWND hwnd = CreateWindowExW(0, L"TypeSelectionDialog", L"Выбор типа литературы",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                CW_USEDEFAULT, CW_USEDEFAULT,
                                300, 250, parent, NULL, NULL, NULL);

    if (hwnd) {
        // Центрируем окно
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UnregisterClassW(L"TypeSelectionDialog", GetModuleHandle(NULL));
    return selectedType;
}

// Сделать заказ по названию (с диалогом выбора типа через кнопки)
void MakeOrder(DatabaseManager& db, int readerId) {
    // Показываем доступную литературу с названиями
    auto results = db.executeQuery(
            "SELECT 'Книга' as type, book_id as id, title, author, section, year "
            "FROM books "
            "UNION ALL "
            "SELECT 'Журнал' as type, magazine_id as id, title, author, section, year "
            "FROM magazines "
            "ORDER BY type, title"
    );
    ShowResultsInWindow(results, "ДОСТУПНАЯ ЛИТЕРАТУРА ДЛЯ ЗАКАЗА");

    // 1. Выбор типа литературы через диалог с кнопками
    int type = ShowTypeSelectionDialog(NULL);
    if (type == 0) {
        return; // Пользователь отменил
    }

    // 2. Ввод названия
    wstring prompt = (type == 1) ? L"Введите название книги:" : L"Введите название журнала:";
    string literatureTitle = ShowInputDialogString(NULL, L"Создание заказа", prompt);
    if (literatureTitle.empty()) return;

    // 3. Поиск литературы по названию
    string checkQuery;
    if (type == 1) {
        checkQuery = "SELECT book_id, title, author, year FROM books WHERE title ILIKE '%" + literatureTitle + "%'";
    } else {
        checkQuery = "SELECT magazine_id, title, author, year FROM magazines WHERE title ILIKE '%" + literatureTitle + "%'";
    }

    auto checkResults = db.executeQuery(checkQuery);
    if (checkResults.size() <= 1) {
        ShowMessage("Литература с названием '" + literatureTitle + "' не найдена", "Ошибка");
        return;
    }

    // 4. Если найдено несколько вариантов - выбор через строковый диалог
    int literatureId;
    string literatureActualTitle;

    if (checkResults.size() > 2) {
        // Показываем список найденных вариантов
        ShowResultsInWindow(checkResults, "НАЙДЕНО НЕСКОЛЬКО ВАРИАНТОВ. ВЫБЕРИТЕ:");

        // Создаем список для выбора
        vector<pair<int, string>> options;
        for (size_t i = 1; i < checkResults.size(); i++) {
            int id = stoi(checkResults[i][0]);
            string title = checkResults[i][1];
            string author = checkResults[i][2];
            string year = checkResults[i][3];
            string display = title + " (" + author + ", " + year + ")";
            options.push_back({id, display});
        }

        // Показываем диалог выбора через строковый ввод
        wstring choicePrompt = L"Выберите вариант:\n";
        for (size_t i = 0; i < options.size(); i++) {
            choicePrompt += to_wstring(i + 1) + L". " + UTF8ToWString(options[i].second) + L"\n";
        }
        choicePrompt += L"\nВведите номер выбранного варианта:";

        string choiceStr = ShowInputDialogString(NULL, L"Выбор литературы", choicePrompt);
        if (choiceStr.empty()) return;

        int choice = 0;
        try {
            choice = stoi(choiceStr);
        } catch (...) {
            ShowMessage("Неверный формат числа", "Ошибка");
            return;
        }

        if (choice < 1 || choice > options.size()) {
            ShowMessage("Неверный выбор", "Ошибка");
            return;
        }

        literatureId = options[choice - 1].first;
        literatureActualTitle = options[choice - 1].second;
    } else {
        // Только один вариант
        literatureId = stoi(checkResults[1][0]);
        literatureActualTitle = checkResults[1][1] + " (" + checkResults[1][2] + ", " + checkResults[1][3] + ")";
    }

    // 5. Проверяем существующие заказы
    string checkExistingQuery;
    if (type == 1) {
        checkExistingQuery =
                "SELECT COUNT(*) FROM queue_orders WHERE book_id = " + to_string(literatureId) +
                " AND reader_id = " + to_string(readerId) + " AND completed = false";
    } else {
        checkExistingQuery =
                "SELECT COUNT(*) FROM queue_orders WHERE magazine_id = " + to_string(literatureId) +
                " AND reader_id = " + to_string(readerId) + " AND completed = false";
    }

    auto existingResults = db.executeQuery(checkExistingQuery);
    if (existingResults.size() > 1 && stoi(existingResults[1][0]) > 0) {
        ShowMessage("У вас уже есть активный заказ на эту литературу", "Ошибка");
        return;
    }

    // 6. Создаем заказ
    string maxOrderQuery = "SELECT COALESCE(MAX(order_id), 0) FROM queue_orders";
    auto maxOrderResult = db.executeQuery(maxOrderQuery);
    int newOrderId = 1;

    if (maxOrderResult.size() > 1) {
        newOrderId = stoi(maxOrderResult[1][0]) + 1;
    }

    string insertQuery;
    if (type == 1) {
        insertQuery =
                "INSERT INTO queue_orders (order_id, reader_id, book_id, order_date, completed) "
                "VALUES (" + to_string(newOrderId) + ", " + to_string(readerId) + ", " +
                to_string(literatureId) + ", CURRENT_DATE, false)";
    } else {
        insertQuery =
                "INSERT INTO queue_orders (order_id, reader_id, magazine_id, order_date, completed) "
                "VALUES (" + to_string(newOrderId) + ", " + to_string(readerId) + ", " +
                to_string(literatureId) + ", CURRENT_DATE, false)";
    }

    if (db.executeCommand(insertQuery)) {
        string successMsg = "Заказ успешно оформлен!\n\n" +
                            string(type == 1 ? "Книга: " : "Журнал: ") + literatureActualTitle + "\n" +
                            "ID заказа: " + to_string(newOrderId) + "\n" +
                            "Статус: В очереди на выдачу";
        ShowMessage(successMsg, "Успех");

        // Показываем обновленный список заказов
        ShowReaderOrders(db, readerId);
    } else {
        ShowMessage("Ошибка оформления заказа", "Ошибка");
    }
}
void ShowReaderOrders(DatabaseManager& db, int readerId) {
    string query =
            "SELECT o.order_id, o.order_date, "
            "CASE WHEN o.completed THEN 'Выполнен' ELSE 'В очереди' END as status, "
            "COALESCE(b.title, m.title) as title, "
            "COALESCE(b.author, m.author) as author, "
            "CASE WHEN b.book_id IS NOT NULL THEN 'Книга' ELSE 'Журнал' END as type "
            "FROM queue_orders o "
            "LEFT JOIN books b ON o.book_id = b.book_id "
            "LEFT JOIN magazines m ON o.magazine_id = m.magazine_id "
            "WHERE o.reader_id = " + to_string(readerId) + " "
                                                           "ORDER BY o.order_date DESC";

    auto results = db.executeQuery(query);

    if (results.size() <= 1) {
        ShowMessage("У вас пока нет заказов", "Мои заказы");
    } else {
        ShowResultsInWindow(results, "МОИ ЗАКАЗЫ");
    }
}
// Показать должников с ФИО и названиями
void ShowDebtors(DatabaseManager& db, int year) {
    string query =
            "SELECT r.name as reader_name, r.phone, i.issue_date, "
            "COALESCE(b.title, m.title) as title, "
            "CASE WHEN b.book_id IS NOT NULL THEN 'Книга' ELSE 'Журнал' END as type "
            "FROM issue_records i "
            "JOIN readers r ON i.reader_id = r.reader_id "
            "LEFT JOIN books b ON i.book_id = b.book_id "
            "LEFT JOIN magazines m ON i.magazine_id = m.magazine_id "
            "WHERE i.returned = false ";

    if (year > 0) {
        query += "AND EXTRACT(YEAR FROM i.issue_date) = " + to_string(year);
    }

    query += " ORDER BY i.issue_date";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "СПИСОК ДОЛЖНИКОВ");
}
// Функция для отображения диалога ввода ID
int ShowInputDialog(HWND parent, const wstring& title, const wstring& prompt, bool isNumber) {
    static int result = -1;
    static wstring inputText;

    WNDCLASSW wc = {};
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        static HWND hEdit;

        switch (msg) {
            case WM_CREATE: {
                HFONT hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

                // Текст подсказки
                CreateWindowW(L"STATIC", L"Введите ID:", WS_CHILD | WS_VISIBLE,
                              10, 10, 200, 20, hwnd, NULL, NULL, NULL);

                // Поле ввода
                hEdit = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                      10, 35, 200, 25, hwnd, NULL, NULL, NULL);

                // Кнопки
                CreateWindowW(L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              50, 70, 60, 30, hwnd, (HMENU)IDC_OK_BUTTON, NULL, NULL);
                CreateWindowW(L"BUTTON", L"Отмена", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              120, 70, 60, 30, hwnd, (HMENU)IDC_CANCEL_BTN, NULL, NULL);

                // Применяем шрифт
                EnumChildWindows(hwnd, [](HWND hwnd, LPARAM lParam) -> BOOL {
                    SendMessageW(hwnd, WM_SETFONT, (WPARAM)lParam, TRUE);
                    return TRUE;
                }, (LPARAM)hFont);

                SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)hFont);
                SetFocus(hEdit);
                break;
            }

            case WM_COMMAND: {
                switch (LOWORD(wParam)) {
                    case IDC_OK_BUTTON: {
                        wchar_t buffer[256];
                        GetWindowTextW(hEdit, buffer, 256);
                        inputText = buffer;

                        if (inputText.empty()) {
                            MessageBoxW(hwnd, L"Введите значение", L"Ошибка", MB_OK | MB_ICONWARNING);
                            break;
                        }

                        try {
                            result = stoi(inputText);
                            DestroyWindow(hwnd);
                        } catch (...) {
                            MessageBoxW(hwnd, L"Введите корректное число", L"Ошибка", MB_OK | MB_ICONERROR);
                        }
                        break;
                    }

                    case IDC_CANCEL_BTN:
                        result = -1;
                        DestroyWindow(hwnd);
                        break;
                }
                break;
            }

            case WM_DESTROY: {
                HFONT hFont = (HFONT)GetWindowLongPtr(hwnd, GWLP_USERDATA);
                if (hFont) DeleteObject(hFont);
                PostQuitMessage(0);
                break;
            }
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    };

    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"InputDialogClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"InputDialogClass", title.c_str(),
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                                250, 150, parent, NULL, NULL, NULL);

    if (hwnd) {
        // Центрируем окно
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UnregisterClassW(L"InputDialogClass", GetModuleHandle(NULL));
    return result;
}
// Рейтинг изданий
void ShowRating(DatabaseManager& db) {
    string query =
            "SELECT title, author, section, readers_count, last_issue_date "
            "FROM ("
            "    SELECT title, author, section, readers_count, last_issue_date "
            "    FROM books "
            "    UNION ALL "
            "    SELECT title, author, section, readers_count, last_issue_date "
            "    FROM magazines"
            ") as literature "
            "WHERE readers_count > 0 "
            "ORDER BY readers_count DESC, last_issue_date DESC "
            "LIMIT 10";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "РЕЙТИНГ ИЗДАНИЙ");
}
// Прием возврата литературы по названию и ФИО
void AcceptReturn(DatabaseManager& db) {
    // Сначала показываем записи о выдаче с ФИО читателей и названиями
    string query =
            "SELECT i.record_id, r.name as reader_name, COALESCE(b.title, m.title) as title, "
            "i.issue_date, i.return_date, "
            "CASE WHEN i.returned THEN 'Да' ELSE 'Нет' END as returned "
            "FROM issue_records i "
            "JOIN readers r ON i.reader_id = r.reader_id "
            "LEFT JOIN books b ON i.book_id = b.book_id "
            "LEFT JOIN magazines m ON i.magazine_id = m.magazine_id "
            "WHERE i.returned = false "
            "ORDER BY i.issue_date DESC";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "ЗАПИСИ О ВЫДАЧЕ (для возврата)");

    // Используем диалоговые окна для ввода названия и ФИО
    string literatureTitle = ShowInputDialogString(NULL, L"Возврат литературы",
                                                   L"Введите название книги/журнала для возврата:");
    if (literatureTitle.empty()) return;

    string readerName = ShowInputDialogString(NULL, L"Возврат литературы",
                                              L"Введите ФИО читателя:");
    if (readerName.empty()) return;

    // Находим запись о выдаче по названию и ФИО
    string findQuery =
            "SELECT i.record_id FROM issue_records i "
            "JOIN readers r ON i.reader_id = r.reader_id "
            "LEFT JOIN books b ON i.book_id = b.book_id "
            "LEFT JOIN magazines m ON i.magazine_id = m.magazine_id "
            "WHERE i.returned = false "
            "AND (b.title ILIKE '%" + literatureTitle + "%' OR m.title ILIKE '%" + literatureTitle + "%') "
                                                                                                     "AND r.name ILIKE '%" + readerName + "%'";

    auto findResults = db.executeQuery(findQuery);

    if (findResults.size() <= 1) {
        ShowMessage("Не найдено активных выдач для читателя '" + readerName +
                    "' с литературой '" + literatureTitle + "'", "Ошибка");
        return;
    }

    // Если найдено несколько записей, показываем выбор
    int recordId;
    if (findResults.size() > 2) {
        // Показываем все подходящие записи для выбора
        string detailedQuery =
                "SELECT i.record_id, r.name, COALESCE(b.title, m.title) as title, i.issue_date "
                "FROM issue_records i "
                "JOIN readers r ON i.reader_id = r.reader_id "
                "LEFT JOIN books b ON i.book_id = b.book_id "
                "LEFT JOIN magazines m ON i.magazine_id = m.magazine_id "
                "WHERE i.returned = false "
                "AND (b.title ILIKE '%" + literatureTitle + "%' OR m.title ILIKE '%" + literatureTitle + "%') "
                                                                                                         "AND r.name ILIKE '%" + readerName + "%'";

        auto detailedResults = db.executeQuery(detailedQuery);
        ShowResultsInWindow(detailedResults, "ВЫБЕРИТЕ ID ЗАПИСИ ДЛЯ ВОЗВРАТА:");

        recordId = ShowInputDialog(NULL, L"Возврат литературы", L"Введите ID записи для возврата:", true);
    } else {
        recordId = stoi(findResults[1][0]); // Берем первую найденную запись
    }

    if (recordId <= 0) {
        return; // Пользователь отменил ввод
    }

    string updateQuery =
            "UPDATE issue_records SET returned = true, return_date = CURRENT_DATE "
            "WHERE record_id = " + to_string(recordId);

    if (db.executeCommand(updateQuery)) {
        // Обновляем статистику
        string updateStats =
                "UPDATE books SET readers_count = readers_count - 1 "
                "WHERE book_id IN (SELECT book_id FROM issue_records WHERE record_id = " + to_string(recordId) + ")";
        db.executeCommand(updateStats);

        updateStats =
                "UPDATE magazines SET readers_count = readers_count - 1 "
                "WHERE magazine_id IN (SELECT magazine_id FROM issue_records WHERE record_id = " + to_string(recordId) + ")";
        db.executeCommand(updateStats);

        ShowMessage("Литература возвращена успешно!", "Успех");
    } else {
        ShowMessage("Ошибка возврата литературы", "Ошибка");
    }
}
// Обработка очереди заказов по ФИО читателя
void ProcessQueue(DatabaseManager& db) {
    // Показываем очередь заказов с ФИО читателей
    string query =
            "SELECT o.order_id, r.name as reader_name, COALESCE(b.title, m.title) as title, o.order_date "
            "FROM queue_orders o "
            "JOIN readers r ON o.reader_id = r.reader_id "
            "LEFT JOIN books b ON o.book_id = b.book_id "
            "LEFT JOIN magazines m ON o.magazine_id = m.magazine_id "
            "WHERE o.completed = false "
            "ORDER BY o.order_date";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "ОЧЕРЕДЬ ЗАКАЗОВ");

    if (results.size() > 1) {
        // Используем диалоговые окна для ввода ФИО читателя и названия литературы
        string readerName = ShowInputDialogString(NULL, L"Выполнение заказа",
                                                  L"Введите ФИО читателя для выполнения заказа:");
        if (readerName.empty()) return;

        string literatureTitle = ShowInputDialogString(NULL, L"Выполнение заказа",
                                                       L"Введите название книги/журнала:");
        if (literatureTitle.empty()) return;

        // Находим заказ по ФИО читателя и названию литературы
        string findQuery =
                "SELECT o.order_id FROM queue_orders o "
                "JOIN readers r ON o.reader_id = r.reader_id "
                "LEFT JOIN books b ON o.book_id = b.book_id "
                "LEFT JOIN magazines m ON o.magazine_id = m.magazine_id "
                "WHERE o.completed = false "
                "AND r.name ILIKE '%" + readerName + "%' "
                                                     "AND (b.title ILIKE '%" + literatureTitle + "%' OR m.title ILIKE '%" + literatureTitle + "%')";

        auto findResults = db.executeQuery(findQuery);

        if (findResults.size() <= 1) {
            ShowMessage("Не найдено активных заказов для читателя '" + readerName +
                        "' с литературой '" + literatureTitle + "'", "Ошибка");
            return;
        }

        // Если найдено несколько заказов, показываем выбор
        int orderId;
        if (findResults.size() > 2) {
            // Показываем все подходящие заказы для выбора
            string detailedQuery =
                    "SELECT o.order_id, r.name, COALESCE(b.title, m.title) as title, o.order_date "
                    "FROM queue_orders o "
                    "JOIN readers r ON o.reader_id = r.reader_id "
                    "LEFT JOIN books b ON o.book_id = b.book_id "
                    "LEFT JOIN magazines m ON o.magazine_id = m.magazine_id "
                    "WHERE o.completed = false "
                    "AND r.name ILIKE '%" + readerName + "%' "
                                                         "AND (b.title ILIKE '%" + literatureTitle + "%' OR m.title ILIKE '%" + literatureTitle + "%')";

            auto detailedResults = db.executeQuery(detailedQuery);
            ShowResultsInWindow(detailedResults, "ВЫБЕРИТЕ ID ЗАКАЗА ДЛЯ ВЫПОЛНЕНИЯ:");

            orderId = ShowInputDialog(NULL, L"Выполнение заказа", L"Введите ID заказа для выполнения:", true);
        } else {
            orderId = stoi(findResults[1][0]); // Берем первый найденный заказ
        }

        if (orderId <= 0) {
            return; // Пользователь отменил ввод
        }

        // Выполняем заказ
        string completeQuery =
                "UPDATE queue_orders SET completed = true "
                "WHERE order_id = " + to_string(orderId);

        if (db.executeCommand(completeQuery)) {
            ShowMessage("Заказ выполнен успешно!", "Успех");

            // Показываем обновленную очередь
            auto updatedResults = db.executeQuery(query);
            ShowResultsInWindow(updatedResults, "ОЧЕРЕДЬ ЗАКАЗОВ (ОБНОВЛЕННАЯ)");
        } else {
            ShowMessage("Ошибка выполнения заказа", "Ошибка");
        }
    }
}
// Показать всю литературу
void ShowAllLiterature(DatabaseManager& db) {
    string query =
            "SELECT 'Книга' as type, book_id as id, title, author, section, year, readers_count "
            "FROM books "
            "UNION ALL "
            "SELECT 'Журнал' as type, magazine_id as id, title, author, section, year, readers_count "
            "FROM magazines "
            "ORDER BY type, year DESC";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "ВСЯ ЛИТЕРАТУРА");
}

// Показать записи о выдаче

void ShowIssueRecords(DatabaseManager& db) {
    string query =
            "SELECT i.record_id, r.name as reader_name, COALESCE(b.title, m.title) as title, "
            "i.issue_date, i.return_date, "
            "CASE WHEN i.returned THEN 'Да' ELSE 'Нет' END as returned "
            "FROM issue_records i "
            "JOIN readers r ON i.reader_id = r.reader_id "
            "LEFT JOIN books b ON i.book_id = b.book_id "
            "LEFT JOIN magazines m ON i.magazine_id = m.magazine_id "
            "ORDER BY i.issue_date DESC";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "ЗАПИСИ О ВЫДАЧЕ");
}
// Показать заказы в очереди с ФИО читателей
void ShowQueueOrders(DatabaseManager& db) {
    string query =
            "SELECT o.order_id, r.name as reader_name, COALESCE(b.title, m.title) as title, "
            "o.order_date, "
            "CASE WHEN o.completed THEN 'Да' ELSE 'Нет' END as completed, "
            "CASE WHEN b.book_id IS NOT NULL THEN 'Книга' ELSE 'Журнал' END as type "
            "FROM queue_orders o "
            "JOIN readers r ON o.reader_id = r.reader_id "
            "LEFT JOIN books b ON o.book_id = b.book_id "
            "LEFT JOIN magazines m ON o.magazine_id = m.magazine_id "
            "ORDER BY o.completed, o.order_date";

    auto results = db.executeQuery(query);
    ShowResultsInWindow(results, "ЗАКАЗЫ В ОЧЕРЕДИ");
}

// Выдача литературы по названию и ФИО
void IssueLiterature(DatabaseManager& db, bool isBook) {
    string typeName = isBook ? "книгу" : "журнал";
    string tableName = isBook ? "books" : "magazines";
    string idName = isBook ? "book_id" : "magazine_id";

    // Показываем доступную литературу
    string availableQuery =
            "SELECT title, author, year FROM " + tableName + " ORDER BY title";
    auto availableResults = db.executeQuery(availableQuery);
    ShowResultsInWindow(availableResults, "ДОСТУПНАЯ ЛИТЕРАТУРА: " + string(isBook ? "КНИГИ" : "ЖУРНАЛЫ"));

    // Используем диалоговые окна для ввода
    wstring prompt = isBook ? L"Введите название книги:" : L"Введите название журнала:";
    string literatureTitle = ShowInputDialogString(NULL, L"Выдача литературы", prompt);
    if (literatureTitle.empty()) return;

    string readerName = ShowInputDialogString(NULL, L"Выдача литературы", L"Введите ФИО читателя:");
    if (readerName.empty()) return;

    // Проверяем существование литературы по названию
    string itemQuery = "SELECT " + idName + ", title FROM " + tableName +
                       " WHERE title ILIKE '%" + literatureTitle + "%'";
    auto itemResults = db.executeQuery(itemQuery);

    if (itemResults.size() <= 1) {
        ShowMessage((isBook ? "Книга" : "Журнал") + string(" с названием '") + literatureTitle + "' не найдена", "Ошибка");
        return;
    }

    // Если найдено несколько вариантов, показываем выбор
    int itemId;
    if (itemResults.size() > 2) {
        ShowResultsInWindow(itemResults, "НАЙДЕНО НЕСКОЛЬКО ВАРИАНТОВ. ВЫБЕРИТЕ ID:");
        itemId = ShowInputDialog(NULL, L"Выбор литературы", L"Введите ID выбранной литературы:", true);
    } else {
        itemId = stoi(itemResults[1][0]); // Берем первый найденный
    }

    // Проверяем существование читателя по ФИО
    string readerQuery = "SELECT reader_id FROM readers WHERE name ILIKE '%" + readerName + "%'";
    auto readerResults = db.executeQuery(readerQuery);

    if (readerResults.size() <= 1) {
        ShowMessage("Читатель с ФИО '" + readerName + "' не найден", "Ошибка");
        return;
    }

    // Если найдено несколько читателей, показываем выбор
    int readerId;
    if (readerResults.size() > 2) {
        ShowResultsInWindow(readerResults, "НАЙДЕНО НЕСКОЛЬКО ЧИТАТЕЛЕЙ. ВЫБЕРИТЕ ID:");
        readerId = ShowInputDialog(NULL, L"Выбор читателя", L"Введите ID выбранного читателя:", true);
    } else {
        readerId = stoi(readerResults[1][0]); // Берем первого найденного
    }

    // Создаем запись о выдаче
    string maxRecordQuery = "SELECT COALESCE(MAX(record_id), 0) FROM issue_records";
    auto maxRecordResult = db.executeQuery(maxRecordQuery);
    int newRecordId = 1;

    if (maxRecordResult.size() > 1) {
        newRecordId = stoi(maxRecordResult[1][0]) + 1;
    }

    string insertQuery;
    if (isBook) {
        insertQuery =
                "INSERT INTO issue_records (record_id, reader_id, book_id, issue_date, returned) "
                "VALUES (" + to_string(newRecordId) + ", " + to_string(readerId) + ", " +
                to_string(itemId) + ", CURRENT_DATE, false)";
    } else {
        insertQuery =
                "INSERT INTO issue_records (record_id, reader_id, magazine_id, issue_date, returned) "
                "VALUES (" + to_string(newRecordId) + ", " + to_string(readerId) + ", " +
                to_string(itemId) + ", CURRENT_DATE, false)";
    }

    if (db.executeCommand(insertQuery)) {
        // Обновляем статистику
        string updateStats =
                "UPDATE " + tableName + " SET readers_count = readers_count + 1, " +
                "last_issue_date = CURRENT_DATE WHERE " + idName + " = " + to_string(itemId);
        db.executeCommand(updateStats);

        string successMsg = (isBook ? "Книга" : "Журнал") +
                            string(" '") + literatureTitle +
                            "' успешно выдана читателю " + readerName +
                            "! ID записи: " + to_string(newRecordId);
        ShowMessage(successMsg, "Успех");
    } else {
        ShowMessage("Ошибка выдачи литературы", "Ошибка");
    }
}
// Оконная процедура меню читателя
LRESULT CALLBACK ReaderMenuProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HFONT hFont;
    static HWND hSearchBtn, hOrdersBtn, hMakeOrderBtn, hAllLitBtn, hExitBtn;

    switch (msg) {
        case WM_CREATE: {
            // Создаем шрифт 
            hFont = CreateFontW(
                    20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET,
                    OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS,
                    L"Segoe UI"
            );


            hSearchBtn = CreateWindowW(L"BUTTON", L"Поиск литературы",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       50, 50, 200, 40, hwnd, (HMENU)1, GetModuleHandle(NULL), NULL);

            hOrdersBtn = CreateWindowW(L"BUTTON", L"Мои заказы",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       50, 100, 200, 40, hwnd, (HMENU)2, GetModuleHandle(NULL), NULL);

            hMakeOrderBtn = CreateWindowW(L"BUTTON", L"Сделать заказ",
                                          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          50, 150, 200, 40, hwnd, (HMENU)3, GetModuleHandle(NULL), NULL);

            hAllLitBtn = CreateWindowW(L"BUTTON", L"Вся литература",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       50, 200, 200, 40, hwnd, (HMENU)4, GetModuleHandle(NULL), NULL);

            hExitBtn = CreateWindowW(L"BUTTON", L"Выход",
                                     WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     50, 250, 200, 40, hwnd, (HMENU)5, GetModuleHandle(NULL), NULL);

            // Применяем шрифт ко всем кнопкам
            SendMessageW(hSearchBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hOrdersBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hMakeOrderBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hAllLitBtn, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hExitBtn, WM_SETFONT, (WPARAM)hFont, TRUE);

            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            SelectObject(hdc, hFont);
            SetTextColor(hdc, RGB(0, 0, 0));

            wstring title = L"Меню читателя (ID: " + to_wstring(g_readerId) + L")";
            TextOutW(hdc, 50, 10, title.c_str(), title.length());

            EndPaint(hwnd, &ps);
            break;
        }

        case WM_COMMAND: {
            int buttonId = LOWORD(wParam);

            try {
                switch (buttonId) {
                    case 1: // Поиск литературы
                        ShowSearchDialog(hwnd, *g_db, g_readerId, false);
                        break;

                    case 2: // Мои заказы
                        if (g_db) {
                            auto results = g_db->executeQuery(
                                    "SELECT o.order_id, o.order_date, o.completed, "
                                    "COALESCE(b.title, m.title) as title "
                                    "FROM queue_orders o "
                                    "LEFT JOIN books b ON o.book_id = b.book_id "
                                    "LEFT JOIN magazines m ON o.magazine_id = m.magazine_id "
                                    "WHERE o.reader_id = " + to_string(g_readerId)
                            );
                            ShowResultsInWindow(results, "Мои заказы");
                        }
                        break;

                    case 3: // Сделать заказ
                        if (g_db) {
                            MakeOrder(*g_db, g_readerId);
                        }
                        break;

                    case 4: // Вся литература
                        if (g_db) {
                            auto results = g_db->executeQuery(
                                    "SELECT 'Книга' as type, book_id as id, title, author, section, year "
                                    "FROM books "
                                    "UNION ALL "
                                    "SELECT 'Журнал' as type, magazine_id as id, title, author, section, year "
                                    "FROM magazines "
                                    "ORDER BY type, year DESC"
                            );
                            ShowResultsInWindow(results, "Вся литература");
                        }
                        break;

                    case 5: // Выход
                        DestroyWindow(hwnd);
                        break;
                }
            }
            catch (const exception& e) {
                ShowMessage("Ошибка: " + string(e.what()), "Ошибка");
            }
            break;
        }

        case WM_DESTROY:
            DeleteObject(hFont);
            if (g_parentHwnd) {
                ShowWindow(g_parentHwnd, SW_SHOW);
            }
            break;

        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

// Оконная процедура меню библиотекаря
LRESULT CALLBACK LibrarianMenuProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static HFONT hFont;
    static HWND hButtons[10];

    switch (msg) {
        case WM_CREATE: {
            hFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                RUSSIAN_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Times New Roman");

            const wchar_t* buttonTexts[] = {
                    L"Учет выдачи/приема",
                    L"Управление очередями",
                    L"Рейтинг изданий",
                    L"Список должников",
                    L"Вся литература",
                    L"Все читатели",
                    L"Поиск литературы",
                    L"Выдать книгу",
                    L"Выдать журнал",
                    L"Выход"
            };

            for (int i = 0; i < 10; i++) {
                hButtons[i] = CreateWindowW(L"BUTTON", buttonTexts[i],
                                            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                            50, 50 + i * 35, 250, 30, hwnd, (HMENU)(i + 1),
                                            GetModuleHandle(NULL), NULL);
                SendMessageW(hButtons[i], WM_SETFONT, (WPARAM)hFont, TRUE);
            }
            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            SelectObject(hdc, hFont);
            SetTextColor(hdc, RGB(0, 0, 0));
            TextOutW(hdc, 50, 15, L"Меню библиотекаря", 17);

            EndPaint(hwnd, &ps);
            break;
        }

        case WM_COMMAND: {
            int buttonId = LOWORD(wParam);

            try {
                if (g_db) {
                    switch (buttonId) {
                        case 1: // Учет выдачи/приема
                            ShowIssueRecords(*g_db);
                            AcceptReturn(*g_db);
                            break;

                        case 2: // Управление очередями
                            ShowQueueOrders(*g_db);
                            ProcessQueue(*g_db);
                            break;

                        case 3: // Рейтинг изданий
                            ShowRating(*g_db);
                            break;

                        case 4: // Список должников
                            ShowDebtors(*g_db, 0);
                            break;

                        case 5: // Вся литература
                            ShowAllLiterature(*g_db);
                            break;

                        case 6: // Все читатели
                            ShowAllReaders(*g_db);
                            break;

                        case 7: // Поиск литературы
                            ShowSearchDialog(hwnd, *g_db, 0, true);
                            break;

                        case 8: // Выдать книгу
                            IssueLiterature(*g_db, true);
                            break;

                        case 9: // Выдать журнал
                            IssueLiterature(*g_db, false);
                            break;

                        case 10: // Выход
                            DestroyWindow(hwnd);
                            break;
                    }
                }
            }
            catch (const exception& e) {
                ShowMessage("Ошибка: " + string(e.what()), "Ошибка");
            }
            break;
        }

        case WM_DESTROY:
            DeleteObject(hFont);
            if (g_parentHwnd) {
                ShowWindow(g_parentHwnd, SW_SHOW);
            }
            break;

        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}
void ShowResultsInWindow(const std::vector<std::vector<std::string>>& data, const std::string& title) {
    if (data.empty()) {
        MessageBoxW(NULL, L"Нет данных для отображения", UTF8ToWString(title).c_str(), MB_OK);
        return;
    }

    // Объявляем структуру для хранения шрифтов
    struct Fonts {
        HFONT editFont;
        HFONT buttonFont;
    };

    // Функция для вычисления максимальной ширины каждой колонки
    auto calculateColumnWidths = [&]() -> std::vector<int> {
        std::vector<int> widths(data[0].size(), 0);

        for (size_t col = 0; col < data[0].size(); col++) {
            // Проверяем заголовок
            int maxWidth = UTF8ToWString(data[0][col]).length();

            // Проверяем данные в колонке
            for (size_t row = 1; row < std::min(data.size(), size_t(50)); row++) {
                if (col < data[row].size()) {
                    int cellWidth = UTF8ToWString(data[row][col]).length();
                    // Ограничиваем максимальную ширину ячейки для читаемости
                    cellWidth = std::min(cellWidth, 35);
                    maxWidth = std::max(maxWidth, cellWidth);
                }
            }

            // Минимальная ширина 8 символов, максимальная 35
            widths[col] = std::max(8, std::min(maxWidth, 35));
        }

        return widths;
    };

    // Функция для форматирования ячейки с фиксированной шириной
    auto formatCell = [](const std::string& cell, int width) -> std::wstring {
        std::wstring wcell = UTF8ToWString(cell);

        if (wcell.length() > width) {
            // Обрезаем длинные значения
            return wcell.substr(0, width - 3) + L"...";
        } else {
            // Дополняем пробелами до нужной ширины
            return wcell + std::wstring(width - wcell.length(), L' ');
        }
    };

    std::vector<int> columnWidths = calculateColumnWidths();
    std::wstring wmessage;

    // Заголовки таблицы
    if (!data.empty()) {
        for (size_t j = 0; j < data[0].size(); j++) {
            wmessage += formatCell(data[0][j], columnWidths[j]) + L" ";
        }
        wmessage += L"\r\n";

        // Разделительная линия
        for (size_t j = 0; j < data[0].size(); j++) {
            wmessage += std::wstring(columnWidths[j], L'─') + L" ";
        }
        wmessage += L"\r\n";
    }

    // Данные таблицы
    for (size_t i = 1; i < data.size(); i++) {
        for (size_t j = 0; j < data[i].size() && j < columnWidths.size(); j++) {
            wmessage += formatCell(data[i][j], columnWidths[j]) + L" ";
        }
        wmessage += L"\r\n";
    }

    std::wstring wtitle = UTF8ToWString(title);

    // Создаем временное окно для отображения
    WNDCLASSW wc = {};
    wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
        if (msg == WM_CREATE) {
            // Получаем данные
            auto* data = reinterpret_cast<std::pair<std::wstring, std::wstring>*>(
                    reinterpret_cast<LPCREATESTRUCT>(lParam)->lpCreateParams
            );

            HWND hEdit = CreateWindowExW(
                    WS_EX_CLIENTEDGE,
                    L"EDIT",
                    data->second.c_str(),
                    WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOHSCROLL,
                    10, 10, 760, 500,
                    hwnd,
                    NULL,
                    GetModuleHandle(NULL),
                    NULL
            );

            // Устанавливаем моноширинный шрифт 
            HFONT hFont = CreateFontW(
                    14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN,
                    L"Consolas"  // Лучше подходит для таблиц чем Courier New
            );
            SendMessageW(hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);

            // Кнопка OK
            HWND hButton = CreateWindowW(
                    L"BUTTON", L"OK",
                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                    350, 520, 100, 30,
                    hwnd,
                    (HMENU)1,
                    GetModuleHandle(NULL),
                    NULL
            );

            // Шрифт для кнопки
            HFONT hButtonFont = CreateFontW(
                    16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS,
                    L"Segoe UI"
            );
            SendMessageW(hButton, WM_SETFONT, (WPARAM)hButtonFont, TRUE);

            // Сохраняем шрифты для последующего удаления
            Fonts* fonts = new Fonts{hFont, hButtonFont};
            SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)fonts);
        }
        else if (msg == WM_COMMAND && LOWORD(wParam) == 1) {
            DestroyWindow(hwnd);
        }
        else if (msg == WM_DESTROY) {
            // Удаляем шрифты
            Fonts* fonts = (Fonts*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
            if (fonts) {
                if (fonts->editFont) DeleteObject(fonts->editFont);
                if (fonts->buttonFont) DeleteObject(fonts->buttonFont);
                delete fonts;
            }
            PostQuitMessage(0);
        }
        else if (msg == WM_SIZE) {
            // При изменении размера окна подстраиваем размер
            HWND hEdit = GetWindow(hwnd, GW_CHILD);
            HWND hButton = NULL;

            if (hEdit) {
                hButton = GetWindow(hEdit, GW_HWNDNEXT);
            }

            if (hEdit) {
                int width = LOWORD(lParam);
                int height = HIWORD(lParam);

                SetWindowPos(hEdit, NULL, 10, 10, width - 20, height - 70, SWP_NOZORDER);

                if (hButton) {
                    SetWindowPos(hButton, NULL, (width - 100) / 2, height - 50, 100, 30, SWP_NOZORDER);
                }
            }
        }
        else {
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }
        return 0;
    };

    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"ResultsWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    auto windowData = std::make_pair(wtitle, wmessage);

    // Динамически вычисляем ширину окна на основе содержимого
    int totalWidth = 0;
    for (int width : columnWidths) {
        totalWidth += width + 1; // +1 для пробела между колонками
    }

    // Ограничиваем минимальную и максимальную ширину
    int windowWidth = std::min(std::max(totalWidth * 8 + 40, 600), 1200);
    int windowHeight = std::min(std::max((int)data.size() * 20 + 100, 400), 800);

    HWND hwnd = CreateWindowExW(
            0,
            L"ResultsWindow",
            wtitle.c_str(),
            WS_OVERLAPPEDWINDOW | WS_VISIBLE,
            CW_USEDEFAULT, CW_USEDEFAULT,
            windowWidth, windowHeight,
            NULL,
            NULL,
            GetModuleHandle(NULL),
            &windowData
    );

    if (hwnd) {
        // Центрируем окно
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        // Цикл сообщений
        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    UnregisterClassW(L"ResultsWindow", GetModuleHandle(NULL));
}

// Меню читателя
void Reader_Menu(DatabaseManager& db, int readerId) {
    g_db = &db;
    g_readerId = readerId;
    g_parentHwnd = GetActiveWindow();

    // Скрываем окно
    ShowWindow(g_parentHwnd, SW_HIDE);
    
    WNDCLASSW wc = {};
    wc.lpfnWndProc = ReaderMenuProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"ReaderMenuClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(L"ReaderMenuClass", L"Меню читателя",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT, 350, 400, NULL, NULL, NULL, NULL);

    if (hwnd) {
        // Центрируем окно
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        // Цикл сообщений
        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
}

// Меню библиотекаря (окно)
void Librarian_Menu(DatabaseManager& db) {
    g_db = &db;
    g_parentHwnd = GetActiveWindow();

    ShowWindow(g_parentHwnd, SW_HIDE);

    WNDCLASSW wc = {};
    wc.lpfnWndProc = LibrarianMenuProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = L"LibrarianMenuClass";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    RegisterClassW(&wc);
    HWND hwnd = CreateWindowW(L"LibrarianMenuClass", L"Меню библиотекаря",
                              WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                              CW_USEDEFAULT, CW_USEDEFAULT, 400, 500, NULL, NULL, NULL, NULL);

    if (hwnd) {
        RECT rc;
        GetWindowRect(hwnd, &rc);
        int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
        int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
        SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

        MSG msg;
        while (GetMessage(&msg, NULL, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }
}

void ShowAllReaders(DatabaseManager& db) {
    auto results = db.executeQuery("SELECT * FROM readers ORDER BY reader_id");
    ShowResultsInWindow(results, "Все читатели");
}
