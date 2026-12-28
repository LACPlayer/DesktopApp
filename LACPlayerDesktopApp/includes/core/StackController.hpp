#ifndef STACKCONTROLLER_HPP
#define STACKCONTROLLER_HPP

#include "Enums.hpp"
#include <QObject>
#include <QQmlEngine>

class StackController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(CategoryIndex currentPageIndex READ currentPageIndex WRITE setCurrentPageIndex NOTIFY currentPageIndexChanged)

public:
    static StackController* instance()
    {
        static StackController* inst = new StackController();
        return inst;
    }

    static StackController* create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    CategoryIndex currentPageIndex() const;
    void setCurrentPageIndex(CategoryIndex index);
    Q_INVOKABLE void goToPage(CategoryIndex targetIndex);

signals:
    void currentPageIndexChanged();

private:
    explicit StackController(QObject *parent = nullptr);
    CategoryIndex _currentPageIndex;
};

#endif
