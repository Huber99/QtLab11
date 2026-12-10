#ifndef DATABASE_H
#define DATABASE_H

#include <QList>
#include <QString>
#include <QStringList>

struct Contact {
    QString name;
    QString phone;
    QString email;
    QString group;
};

class Database
{
public:
    explicit Database();
    ~Database();

    bool open(QString* error = nullptr);
    bool ensureSchema(QString* error = nullptr);
    bool seedIfEmpty(QString* error = nullptr);

    bool bulkInsert(const QList<Contact>& contacts, QString* error = nullptr);
    bool addContact(const Contact& contact, QString* error = nullptr);
    bool removeContact(int index, QString* error = nullptr);
    bool updateContact(int index, const Contact& contact, QString* error = nullptr);

    int contactCount() const;
    QStringList groups() const;
    QString firstPhone() const;

    const QList<Contact>& contacts() const { return m_contacts; }
    QString path() const { return m_path; }

private:
    QList<Contact> m_contacts;
    QString m_path;

    void saveToFile();
    void loadFromFile();
};

#endif // DATABASE_H