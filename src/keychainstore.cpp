#include "keychainstore.h"

#include <keychain.h>
#include <QEventLoop>

namespace {

bool startAndWait(QKeychain::Job *job, QString *error)
{
    QEventLoop loop;
    QObject::connect(job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
    job->start();
    loop.exec();
    if (job->error() != QKeychain::NoError) {
        if (error)
            *error = job->errorString();
        return false;
    }
    return true;
}

} // namespace

bool KeychainStore::save(const QString &service, const QString &key, const QString &secret, QString *error)
{
    auto *job = new QKeychain::WritePasswordJob(service);
    job->setAutoDelete(false);
    job->setKey(key);
    job->setTextData(secret);
    const bool ok = startAndWait(job, error);
    delete job;
    return ok;
}

QString KeychainStore::load(const QString &service, const QString &key, bool *ok)
{
    auto *job = new QKeychain::ReadPasswordJob(service);
    job->setAutoDelete(false);
    job->setKey(key);
    QString err;
    const bool success = startAndWait(job, &err);
    const QString data = job->textData();
    delete job;
    if (ok)
        *ok = success;
    return success ? data : QString();
}

bool KeychainStore::remove(const QString &service, const QString &key, QString *error)
{
    auto *job = new QKeychain::DeletePasswordJob(service);
    job->setAutoDelete(false);
    job->setKey(key);
    const bool ok = startAndWait(job, error);
    delete job;
    return ok;
}
