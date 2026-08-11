#pragma once

#include <QString>

class KeychainStore
{
public:
    static bool save(const QString &service, const QString &key, const QString &secret, QString *error = nullptr);
    static QString load(const QString &service, const QString &key, bool *ok = nullptr);
    static bool remove(const QString &service, const QString &key, QString *error = nullptr);
};
