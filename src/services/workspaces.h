#pragma once
// Virtual desktops ("workspaces") through KWin's org.kde.KWin.VirtualDesktopManager,
// and KWin's own Overview / Grid View effects for the workspace overview.
#include <QAbstractListModel>
#include <QQmlEngine>

class Workspaces : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString current READ current NOTIFY currentChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY currentChanged)
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Roles { IdRole = Qt::UserRole + 1, NameRole, NumberRole, CurrentRole };
    explicit Workspaces(QObject *parent = nullptr);
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString current() const { return m_current; }
    int currentIndex() const;
    int count() const { return m_desktops.size(); }

    Q_INVOKABLE void activate(const QString &id);
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void add();
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void rename(const QString &id, const QString &name);
    Q_INVOKABLE void overview();
    Q_INVOKABLE void gridView();

Q_SIGNALS:
    void currentChanged();
    void countChanged();

private Q_SLOTS:
    void reload();
    void onCurrentChanged(const QString &id);

private:
    struct Desktop {
        QString id, name;
        int number;
    };
    QList<Desktop> m_desktops;
    QString m_current;
};
