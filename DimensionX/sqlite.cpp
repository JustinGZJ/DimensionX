#include "pch.h"
#include "sqlite.h"

Sqlite::Sqlite() {}

bool Sqlite::connect()
{
    if(QSqlDatabase::contains("qt_sql_default_connection"))
    {
        database = QSqlDatabase::database("qt_sql_default_connection");
        qDebug() << "connect database ok";
        return true;
    }
    else
    {
        qDebug() << "connect database failed";
        return false;
    }
}
