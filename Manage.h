#pragma once
#include <libpq-fe.h>
#include <string>
#include <iostream>
#include <vector>
#include <iomanip>

using namespace std;

class DatabaseManager {
private:
    PGconn* connection;

public:
    DatabaseManager(const string& conninfo) {
        connection = PQconnectdb(conninfo.c_str());
        if (PQstatus(connection) != CONNECTION_OK) {
            throw runtime_error("Ошибка подключения: " + string(PQerrorMessage(connection)));
        }
        cout << "✓ Подключение к БД установлено" << endl;
    }

    ~DatabaseManager() {
        if (connection) {
            PQfinish(connection);
            cout << "✓ Подключение к БД закрыто" << endl;
        }
    }

    PGconn* getConnection() { return connection; }

    vector<vector<string>> executeQuery(const string& query) {
        PGresult* res = PQexec(connection, query.c_str());
        vector<vector<string>> results;

        if (PQresultStatus(res) != PGRES_TUPLES_OK) {
            cerr << " Ошибка запроса: " << PQerrorMessage(connection) << endl;
            PQclear(res);
            return results;
        }

        int rows = PQntuples(res);
        int cols = PQnfields(res);

        // Заголовки
        vector<string> headers;
        for (int i = 0; i < cols; i++) {
            headers.push_back(PQfname(res, i));
        }
        results.push_back(headers);

        // Данные
        for (int i = 0; i < rows; i++) {
            vector<string> row;
            for (int j = 0; j < cols; j++) {
                row.push_back(PQgetvalue(res, i, j) ? PQgetvalue(res, i, j) : "NULL");
            }
            results.push_back(row);
        }

        PQclear(res);
        return results;
    }

    bool executeCommand(const string& query) {
        PGresult* res = PQexec(connection, query.c_str());
        bool success = (PQresultStatus(res) == PGRES_COMMAND_OK);

        if (!success) {
            cerr << " Ошибка команды: " << PQerrorMessage(connection) << endl;
        }

        PQclear(res);
        return success;
    }

};
