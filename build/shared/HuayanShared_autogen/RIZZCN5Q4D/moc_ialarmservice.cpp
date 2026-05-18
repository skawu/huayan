/****************************************************************************
** Meta object code from reading C++ file 'ialarmservice.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.8.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../shared/core/services/ialarmservice.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ialarmservice.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN13IAlarmServiceE_t {};
} // unnamed namespace


#ifdef QT_MOC_HAS_STRINGDATA
static constexpr auto qt_meta_stringdata_ZN13IAlarmServiceE = QtMocHelpers::stringData(
    "IAlarmService",
    "alarmTriggered",
    "",
    "AlarmEvent",
    "event",
    "alarmAcknowledged",
    "alarmId",
    "alarmCleared",
    "alarmStateChanged",
    "activeAlarms",
    "QList<AlarmEvent>",
    "alarmHistory",
    "acknowledgeAlarm",
    "clearAlarm",
    "addAlarmRule",
    "AlarmRule",
    "rule",
    "addAlarmRules",
    "QList<AlarmRule>",
    "rules",
    "removeAlarmRule",
    "ruleId",
    "alarmRules"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA

Q_CONSTINIT static const uint qt_meta_data_ZN13IAlarmServiceE[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
      12,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       4,       // signalCount

 // signals: name, argc, parameters, tag, flags, initial metatype offsets
       1,    1,   86,    2, 0x06,    1 /* Public */,
       5,    1,   89,    2, 0x06,    3 /* Public */,
       7,    1,   92,    2, 0x06,    5 /* Public */,
       8,    1,   95,    2, 0x06,    7 /* Public */,

 // methods: name, argc, parameters, tag, flags, initial metatype offsets
       9,    0,   98,    2, 0x102,    9 /* Public | MethodIsConst  */,
      11,    0,   99,    2, 0x102,   10 /* Public | MethodIsConst  */,
      12,    1,  100,    2, 0x02,   11 /* Public */,
      13,    1,  103,    2, 0x02,   13 /* Public */,
      14,    1,  106,    2, 0x02,   15 /* Public */,
      17,    1,  109,    2, 0x02,   17 /* Public */,
      20,    1,  112,    2, 0x02,   19 /* Public */,
      22,    0,  115,    2, 0x102,   21 /* Public | MethodIsConst  */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, 0x80000000 | 3,    4,

 // methods: parameters
    0x80000000 | 10,
    0x80000000 | 10,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, QMetaType::QString,    6,
    QMetaType::Void, 0x80000000 | 15,   16,
    QMetaType::Void, 0x80000000 | 18,   19,
    QMetaType::Void, QMetaType::QString,   21,
    0x80000000 | 18,

       0        // eod
};

Q_CONSTINIT const QMetaObject IAlarmService::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_meta_stringdata_ZN13IAlarmServiceE.offsetsAndSizes,
    qt_meta_data_ZN13IAlarmServiceE,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_tag_ZN13IAlarmServiceE_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<IAlarmService, std::true_type>,
        // method 'alarmTriggered'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const AlarmEvent &, std::false_type>,
        // method 'alarmAcknowledged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'alarmCleared'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'alarmStateChanged'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const AlarmEvent &, std::false_type>,
        // method 'activeAlarms'
        QtPrivate::TypeAndForceComplete<QList<AlarmEvent>, std::false_type>,
        // method 'alarmHistory'
        QtPrivate::TypeAndForceComplete<QList<AlarmEvent>, std::false_type>,
        // method 'acknowledgeAlarm'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'clearAlarm'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'addAlarmRule'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const AlarmRule &, std::false_type>,
        // method 'addAlarmRules'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QList<AlarmRule> &, std::false_type>,
        // method 'removeAlarmRule'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>,
        // method 'alarmRules'
        QtPrivate::TypeAndForceComplete<QList<AlarmRule>, std::false_type>
    >,
    nullptr
} };

void IAlarmService::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<IAlarmService *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->alarmTriggered((*reinterpret_cast< std::add_pointer_t<AlarmEvent>>(_a[1]))); break;
        case 1: _t->alarmAcknowledged((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 2: _t->alarmCleared((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 3: _t->alarmStateChanged((*reinterpret_cast< std::add_pointer_t<AlarmEvent>>(_a[1]))); break;
        case 4: { QList<AlarmEvent> _r = _t->activeAlarms();
            if (_a[0]) *reinterpret_cast< QList<AlarmEvent>*>(_a[0]) = std::move(_r); }  break;
        case 5: { QList<AlarmEvent> _r = _t->alarmHistory();
            if (_a[0]) *reinterpret_cast< QList<AlarmEvent>*>(_a[0]) = std::move(_r); }  break;
        case 6: _t->acknowledgeAlarm((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 7: _t->clearAlarm((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 8: _t->addAlarmRule((*reinterpret_cast< std::add_pointer_t<AlarmRule>>(_a[1]))); break;
        case 9: _t->addAlarmRules((*reinterpret_cast< std::add_pointer_t<QList<AlarmRule>>>(_a[1]))); break;
        case 10: _t->removeAlarmRule((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1]))); break;
        case 11: { QList<AlarmRule> _r = _t->alarmRules();
            if (_a[0]) *reinterpret_cast< QList<AlarmRule>*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            using _q_method_type = void (IAlarmService::*)(const AlarmEvent & );
            if (_q_method_type _q_method = &IAlarmService::alarmTriggered; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 0;
                return;
            }
        }
        {
            using _q_method_type = void (IAlarmService::*)(const QString & );
            if (_q_method_type _q_method = &IAlarmService::alarmAcknowledged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 1;
                return;
            }
        }
        {
            using _q_method_type = void (IAlarmService::*)(const QString & );
            if (_q_method_type _q_method = &IAlarmService::alarmCleared; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 2;
                return;
            }
        }
        {
            using _q_method_type = void (IAlarmService::*)(const AlarmEvent & );
            if (_q_method_type _q_method = &IAlarmService::alarmStateChanged; *reinterpret_cast<_q_method_type *>(_a[1]) == _q_method) {
                *result = 3;
                return;
            }
        }
    }
}

const QMetaObject *IAlarmService::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *IAlarmService::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ZN13IAlarmServiceE.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int IAlarmService::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 12)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 12)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 12;
    }
    return _id;
}

// SIGNAL 0
void IAlarmService::alarmTriggered(const AlarmEvent & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}

// SIGNAL 1
void IAlarmService::alarmAcknowledged(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 1, _a);
}

// SIGNAL 2
void IAlarmService::alarmCleared(const QString & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 2, _a);
}

// SIGNAL 3
void IAlarmService::alarmStateChanged(const AlarmEvent & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(std::addressof(_t1))) };
    QMetaObject::activate(this, &staticMetaObject, 3, _a);
}
QT_WARNING_POP
