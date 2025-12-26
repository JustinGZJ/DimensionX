#ifndef SQLITE_H
#define SQLITE_H

#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>


class Sqlite
{
public:
    Sqlite();

    bool connect();
private:
    QSqlDatabase database;
    QString Path = "./DB/DimX.db";

    bool isConnected = false;
};

#endif // SQLITE_H
