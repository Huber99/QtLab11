#include "database.h"
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QFileInfo>

Database::Database() {}

Database::~Database() {}

QString defaultPath() {
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath("phonebook_data.json");
}

bool Database::open(QString* error) {
    m_path = defaultPath();
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    loadFromFile();
    return true;
}

bool Database::ensureSchema(QString* error) {
    // Схема не нужна, данные хранятся в JSON
    return true;
}

bool Database::seedIfEmpty(QString* error) {
    if (!m_contacts.isEmpty()) return true;

    m_contacts = {
        { "Иванов Иван", "+79001112233", "ivanov@example.com", "Работа" },
        { "Петрова Анна", "+79002223344", "petrova@example.com", "Работа" },
        { "Сидоров Пётр", "+79003334455", "sidorov@example.com", "Семья" },
        { "Кузнецова Ольга", "+79004445566", "kuznetsova@example.com", "Друзья" },
        { "Смирнов Алексей", "+79005556677", "smirnov@example.com", "Друзья" }
    };
    saveToFile();
    return true;
}

bool Database::bulkInsert(const QList<Contact>& contacts, QString* error) {
    for (const auto& c : contacts) {
        m_contacts.append(c);
    }
    saveToFile();
    return true;
}

bool Database::addContact(const Contact& contact, QString* error) {
    m_contacts.append(contact);
    saveToFile();
    return true;
}

bool Database::removeContact(int index, QString* error) {
    if (index >= 0 && index < m_contacts.size()) {
        m_contacts.removeAt(index);
        saveToFile();
        return true;
    }
    return false;
}

bool Database::updateContact(int index, const Contact& contact, QString* error) {
    if (index >= 0 && index < m_contacts.size()) {
        m_contacts[index] = contact;
        saveToFile();
        return true;
    }
    return false;
}

int Database::contactCount() const {
    return m_contacts.size();
}

QStringList Database::groups() const {
    QStringList result;
    for (const auto& c : m_contacts) {
        if (!result.contains(c.group)) result.append(c.group);
    }
    result.sort();
    return result;
}

QString Database::firstPhone() const {
    if (m_contacts.isEmpty()) return QString();
    return m_contacts.first().phone;
}

void Database::saveToFile() {
    QJsonArray array;
    for (const auto& c : m_contacts) {
        QJsonObject obj;
        obj["name"] = c.name;
        obj["phone"] = c.phone;
        obj["email"] = c.email;
        obj["group"] = c.group;
        array.append(obj);
    }
    QFile file(m_path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(QJsonDocument(array).toJson());
        file.close();
    }
}

void Database::loadFromFile() {
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly)) return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isArray()) return;

    m_contacts.clear();
    for (const auto& val : doc.array()) {
        QJsonObject obj = val.toObject();
        Contact c;
        c.name = obj["name"].toString();
        c.phone = obj["phone"].toString();
        c.email = obj["email"].toString();
        c.group = obj["group"].toString();
        m_contacts.append(c);
    }
    file.close();
}