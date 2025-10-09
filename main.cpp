#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#include <windows.h>
#include <string>
#include "Header.h"
using namespace std;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static HWND hEditName, hEditPhone, hButton;
    static HFONT hFont; // глобальный шрифт для окна

    switch (uMsg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            // Устанавливаем созданный шрифт для вывода текста
            SelectObject(hdc, hFont);
            SetTextColor(hdc, RGB(0, 0, 0));

            const wchar_t* greeting = L"Добро пожаловать в библиотечную систему!";
            TextOutW(hdc, 10, 10, greeting, wcslen(greeting));

            const wchar_t* fioLabel = L"ФИО:";
            const wchar_t* phoneLabel = L"Телефон:";
            TextOutW(hdc, 10, 50, fioLabel, wcslen(fioLabel));
            TextOutW(hdc, 10, 80, phoneLabel, wcslen(phoneLabel));

            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CREATE: {
            // Создаем шрифт с поддержкой кириллицы 
            hFont = CreateFontW(
                    20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                    RUSSIAN_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS,
                    L"Segoe UI"
            );


            // Создание полей ввода и кнопки
            hEditName = CreateWindowW(L"EDIT", L"",
                                      WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                      100, 40, 250, 25, hwnd, NULL,
                                      GetModuleHandle(NULL), NULL);

            hEditPhone = CreateWindowW(L"EDIT", L"",
                                       WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                       100, 80, 250, 25, hwnd, NULL,
                                       GetModuleHandle(NULL), NULL);

            hButton = CreateWindowW(L"BUTTON", L"Войти",
                                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    150, 120, 100, 30, hwnd, (HMENU)1,
                                    GetModuleHandle(NULL), NULL);

            // Применяем шрифт ко всем элементам управления
            SendMessageW(hEditName, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hEditPhone, WM_SETFONT, (WPARAM)hFont, TRUE);
            SendMessageW(hButton, WM_SETFONT, (WPARAM)hFont, TRUE);
            break;
        }

        case WM_COMMAND:
            if (LOWORD(wParam) == 1) {
                wchar_t wname[256], wphone[100];

                // Получаем текст из полей ввода
                GetWindowTextW(hEditName, wname, 256);
                GetWindowTextW(hEditPhone, wphone, 100);

                // Проверяем, что поля не пустые
                if (wcslen(wname) != 0 && wcslen(wphone) != 0) {
                    // Конвертируем в UTF-8
                    wstring name(wname);
                    wstring phone(wphone);
                    string strName = WStringToUTF8(name);
                    string strPhone = WStringToUTF8(phone);

                    try {
                        // Подключаемся к базе данных
                        string conninfo = "dbname=library1 user=postgres password=tav18011976 hostaddr=127.0.0.1 port=5432 options='-c client_encoding=UTF8'";

                        DatabaseManager db(conninfo);

                        // Проверяем подключение
                        if (PQstatus(db.getConnection()) != CONNECTION_OK) {
                            MessageBoxW(hwnd, L"Ошибка подключения к базе данных", L"Ошибка", MB_OK | MB_ICONERROR);
                            break;
                        }

                        // Авторизация
                        int ID = Authorization(db, strName, strPhone);

                        // Скрываем окно авторизации вместо уничтожения
                        ShowWindow(hwnd, SW_HIDE);

                        if (ID == 0) {
                            Librarian_Menu(db);
                        }
                        else if (ID > 0) {
                            Reader_Menu(db, ID);
                        }
                        else {
                            MessageBoxW(hwnd, L"Ошибка авторизации", L"Ошибка", MB_OK | MB_ICONERROR);
                        }

                        // Показываем окно авторизации снова после выхода из меню
                        ShowWindow(hwnd, SW_SHOW);

                        // Очищаем поля для следующего входа
                        SetWindowTextW(hEditName, L"");
                        SetWindowTextW(hEditPhone, L"");

                    }
                    catch (const exception& e) {
                        // Используем Unicode версию MessageBox для сообщений об ошибках
                        string errorMsg = "Ошибка: " + string(e.what());
                        wstring werrorMsg = UTF8ToWString(errorMsg);
                        MessageBoxW(hwnd, werrorMsg.c_str(), L"Ошибка подключения", MB_OK | MB_ICONERROR);
                    }
                    catch (...) {
                        MessageBoxW(hwnd, L"Неизвестная ошибка", L"Ошибка", MB_OK | MB_ICONERROR);
                    }
                }
                else {
                    MessageBoxW(hwnd, L"Заполните все поля", L"Ошибка", MB_OK | MB_ICONERROR);
                }
            }
            break;
        case WM_DESTROY:
            DeleteObject(hFont); // освобождаем шрифт
            PostQuitMessage(0);
            return 0;

        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}
int main() {
    // Настройка консоли для русского языка
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    //system("chcp 65001");
    //setlocale(LC_ALL, "Russian");


    const wchar_t CLASS_NAME[] = L"LibraryWindow";

    // Использовать WNDCLASSW вместо WNDCLASS
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    // Использовать RegisterClassW вместо RegisterClass
    if (!RegisterClassW(&wc)) {
        MessageBoxW(NULL, L"Ошибка регистрации класса окна", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }

    // Использовать CreateWindowExW вместо CreateWindowEx
    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"Библиотечная система - Авторизация",
                                WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                                500, 250, NULL, NULL, NULL, NULL);

    if (!hwnd) {
        MessageBoxW(NULL, L"Ошибка создания окна", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }

    // Центрирование окна
    RECT rc;
    GetWindowRect(hwnd, &rc);
    int x = (GetSystemMetrics(SM_CXSCREEN) - (rc.right - rc.left)) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - (rc.bottom - rc.top)) / 2;
    SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOSIZE);

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
