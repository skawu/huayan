/****************************************************************************
** Meta object code from reading C++ file 'ihistoryservice.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.8.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../shared/core/services/ihistoryservice.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ihistoryservice.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 68
#error "This file was generated using the moc from 6.8.3. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN15IHistoryServiceE_t {};
} // unnamed namespace


#ifdef QT_MOC_HAS_STRINGDATA
static constexpr auto qt_meta_stringdata_ZN15IHistoryServiceE = QtMocHelpers::stringData(
    "IHistoryService",
    "newDataPoint",
    "",
    "DataPoint",
    "point",
    "historyCleared",
    "tagName",
    "trendConfigChanged",
    "queryHistory",
    "QList<DataPoint>",
    "startTime",
    "endTime",
    "SampleMode",
    "mode",
    "queryMultiHistory",
    "QMap<QString,QList<DataPoint>>",
    "tagNames",
    "addTrendConfig",
    "TrendConfig",
    "config",
    "addTrendConfigs",
    "QList<TrendConfig>",
    "configs",
    "removeTrendConfig",
    "configId",
    "trendConfigs",
    "exportToCsv",
    "filePath",
    "clearHistory",
    "clearAll"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA

Q_CONSTINIT static const uint qt_meta_data_ZN15IHistoryServiceE[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      14,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       3,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    1,   98,    2, 0x06,    1 /* Public */,
       5,    1,  101,    2, 0x06,    3 /* Public */,
       7,    0,  104,    2, 0x06,    5 /* Public */,

 // methods: name, argc, parameters, tag, flags, initial metatype offsets
       8,    4,  105,    2, 0x02,    6 /* Public */,
       8,    3,  114,    2, 0x22,   11 /* Public | MethodCloned */,
      14,    4,  121,    2, 0x02,   15 /* Public */,
      14,    3,  130,    2, 0x22,   20 /* Public | MethodCloned */,
      17,    1,  137,    2, 0x02,   24 /* Public */,
      20,    1,  140,    2, 0x02,   26 /* Public */,
      23,    1,  143,    2, 0x02,   28 /* Public */,
      25,    0,  146,    2, 0x102,   30 /* Public | MethodIsConst  */,
      26,    4,  147,    2, 0x02,   31 /* Public */,
      28,    1,  156,    2, 0x02,   36 /* Public */,
      29,    0,  159,    2, 0x02,   38 /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void,

 // methods: parameters
    0x80000000 | 9, QMetaType::QString, QMetaType::QDateTime, QMetaType::QDateTime, 0x80000000 | 12,    6,   10,   11,   13,
    0x80000000 | 9, QMetaType::QString, QMetaType::QDateTime, QMetaType::QDateTime,    6,   10,   11,
    0x80000000 | 15, QMetaType::QStringList, QMetaType::QDateTime, QMetaType::QDateTime, 0x80000000 | 12,   16,   10,   11,   13,
    0x80000000 | 15, QMetaType::QStringList, QMetaType::QDateTime, QMetaType::QDateTime,   16,   10,   11,
    QMetaType::Void, 0x80000000 | 18,   19,
    QMetaType::Void, 0x80000000 | 21,   22,
    QMetaType::Void, QMetaType::QString,   24,
    0x80000000 | 21,
    QMetaType::Bool, QMetaType::QString, QMetaType::QStringList, QMetaType::QDateTime, QMetaType::QDateTime,   27,   16,   10,   11,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void,

       0        // eod
};

Q_CONSTINIT const QMetaObject IHistoryService::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_ZN15IHistoryServiceE.offsetsAndSizes,
    qt_meta_data_ZN15IHistoryServiceE,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_tag_ZN15IHistoryServiceE_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<IHistoryService, std::true_type>,
        // method 'newDataPoint'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const DataPoint &, std::false_type>,
        // method 'historyCleared'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'trendConfigChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        // method 'queryHistory'
        QtPrivate::TypeAndForceComplete<QList<DataPoint>, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<SampleMode, std::false_type>,
        // method 'queryHistory'
        QtPrivate::TypeAndForceComplete<QList<DataPoint>, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        // method 'queryMultiHistory'
        QtPrivate::TypeAndForceComplete<QMap<QString,QList<DataPoint>>, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QStringList &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<SampleMode, std::false_type>,
        // method 'queryMultiHistory'
        QtPrivate::TypeAndForceComplete<QMap<QString,QList<DataPoint>>, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QStringList &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        // method 'addTrendConfig'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const TrendConfig &, std::false_type>,
        // method 'addTrendConfigs'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QList<TrendConfig> &, std::false_type>,
        // method 'removeTrendConfig'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'trendConfigs'
        QtPrivate::TypeAndForceComplete<QList<TrendConfig>, std::false_type>,
        // method 'exportToCsv'
        QtPrivate::TypeAndForceComplete<bool, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QStringList &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QDateTime &, std::false_type>,
        // method 'clearHistory'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'clearAll'
        QtPrivate::TypeAndForceComplete<void, std::false_type>
    >,
    nullptr
} };

void IHistoryService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<IHistoryService *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->newDataPoint((*reinterpret_cast< std::add_pointer_t<DataPoint>>(_a[1]))); break;
        case 1: _t->historyCleared((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 2: _t->trendConfigChanged(); break;
        case 3: { QList<DataPoint> _r = _t->queryHistory((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<SampleMode>>(_a[4])));
            if (_a[0]) *reinterpret_cast< QList<DataPoint>*>(_a[0]) = std::move(_r); }  break;
        case 4: { QList<DataPoint> _r = _t->queryHistory((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[3])));
            if (_a[0]) *reinterpret_cast< QList<DataPoint>*>(_a[0]) = std::move(_r); }  break;
        case 5: { QMap<QString,QList<DataPoint>> _r = _t->queryMultiHistory((*reinterpret_cast< std::add_pointer_t<QStringList>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<SampleMode>>(_a[4])));
            if (_a[0]) *reinterpret_cast< QMap<QString,QList<DataPoint>>*>(_a[0]) = std::move(_r); }  break;
        case 6: { QMap<QString,QList<DataPoint>> _r = _t->queryMultiHistory((*reinterpret_cast< std::add_pointer_t<QStringList>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[3])));
            if (_a[0]) *reinterpret_cast< QMap<QString,QList<DataPoint>>*>(_a[0]) = std::move(_r); }  break;
        case 7: _t->addTrendConfig((*reinterpret_cast< std::add_pointer_t<TrendConfig>>(_a[1]))); break;
        case 8: _t->addTrendConfigs((*reinterpret_cast< std::add_pointer_t<QList<TrendConfig>>>(_a[1]))); break;
        case 9: _t->removeTrendConfig((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 10: { QList<TrendConfig> _r = _t->trendConfigs();
            if (_a[0]) *reinterpret_cast< QList<TrendConfig>*>(_a[0]) = std::move(_r); }  break;
        case 11: { bool _r = _t->exportToCsv((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QStringList>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[3])),(*reinterpret_cast< std::add_pointer_t<QDateTime>>(_a[4])));
            if (_a[0]) *reinterpret_cast< bool*>(_a[0]) = std::move(_r); }  break;
        case 12: _t->clearHistory((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 13: _t->clearAll(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _q_method_type = void (IHistoryService::*)(const DataPoint & );
            if (_q_method_type _q_method = &IHistoryService::newDataPoint; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _q_method_type = void (IHistoryService::*)(const QString & );
            if (_q_method_type _q_method = &IHistoryService::historyCleared; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _q_method_type = void (IHistoryService::*)();
            if (_q_method_type _q_method = &IHistoryService::trendConfigChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
    }
}

const QMetaObject *IHistoryService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *IHistoryService::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ZN15IHistoryServiceE.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int IHistoryService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 14)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 14;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 14)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 14;
    }
    return _id;
}

// SIGNAL 0
void IHistoryService::newDataPoint(const DataPoint & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void IHistoryService::historyCleared(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void IHistoryService::trendConfigChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}
QT_WARNING_POP
