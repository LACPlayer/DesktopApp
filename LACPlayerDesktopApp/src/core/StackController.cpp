#include "StackController.hpp"
#include "Enums.hpp"

StackController::StackController(QObject *parent)
: QObject(parent), _currentPageIndex(CategoryIndex::Home)
{}

StackController* StackController::instance()
{
    static StackController* inst = new StackController();
    return inst;
}

StackController* StackController::create(QQmlEngine* qmlEngine, QJSEngine* jsEngine)
{
    Q_UNUSED(qmlEngine)
    Q_UNUSED(jsEngine)
    return StackController::instance();
}

CategoryIndex StackController::currentPageIndex() const
{
    return _currentPageIndex;
}

void StackController::setCurrentPageIndex(CategoryIndex index)
{
    if (_currentPageIndex != index)
    {
        _currentPageIndex = index;
        emit currentPageIndexChanged();
    }
}

void StackController::goToPage(CategoryIndex targetIndex)
{
    setCurrentPageIndex(targetIndex);
}
