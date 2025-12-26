#ifndef TOOLS_H
#define TOOLS_H
#include <iostream>
#include <unordered_map>
#include <QDir>
#include <QFileInfo>


namespace  MSerials{


class Tools{
public:
    Tools(){}

    static std::vector<QString> _DataFileNames(QString path)
    {
        std::vector<QString> Names;
        QDir dir(path);
        if (!dir.exists())
        {
            return Names;
        }

        dir.setFilter(QDir::Dirs|QDir::Files);
        dir.setSorting(QDir::DirsFirst);
        QFileInfoList list = dir.entryInfoList();
        int i=0;
        do{

            QFileInfo fileInfo = list.at(i);
            if(fileInfo.fileName()=="." || fileInfo.fileName()=="..")
            {
                i++;
                continue;
            }
            bool bisDir=fileInfo.isDir();
            if(!bisDir && fileInfo.fileName().endsWith(".ini", Qt::CaseInsensitive))
            {
                // auto fn = fileInfo.fileName().truncate(fileInfo.fileName().lastIndexOf("."));
                //   QFileInfo info(fileName);
                Names.push_back(fileInfo.baseName());
            }
            i++;
        }while(i<list.size());

        return Names;
    }




    static std::vector<QString> DirNames(QString path)
    {
    std::vector<QString> Names;
    QDir dir(path);
    if (!dir.exists())
    {
        return Names;
    }

    dir.setFilter(QDir::Dirs|QDir::Files);
    dir.setSorting(QDir::DirsFirst);
    QFileInfoList list = dir.entryInfoList();
    int i=0;
    do{

        QFileInfo fileInfo = list.at(i);
        if(fileInfo.fileName()=="." || fileInfo.fileName()=="..")
        {
            i++;
            continue;
        }
        bool bisDir=fileInfo.isDir();
        if(bisDir)
        {
            Names.push_back(fileInfo.fileName());
        }
        i++;
    }while(i<list.size());

    return Names;
    }





};
}

#endif // TOOLS_H
