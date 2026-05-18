/****************************************************************************
** Meta object code from reading C++ file 'bindingengine.h'
**
** Created by: The Qt Meta Object Compiler version 68 (Qt 6.8.3)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../shared/core/services/impl/bindingengine.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'bindingengine.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN13BindingEngineE_t {};
} // unnamed namespace


#ifdef QT_MOC_HAS_STRINGDATA
static constexpr auto qt_meta_stringdata_ZN13BindingEngineE = QtMocHelpers::stringData(
    "BindingEngine",
    "setDataBridge",
    "",
    "RuntimeDataBridge*",
    "dataBridge",
    "bindingIds",
    "bindingConfig",
    "QVariantMap",
    "bindingId"
);
#else  // !QT_MOC_HAS_STRINGDATA
#error "qtmochelpers.h not found or too old."
#endif // !QT_MOC_HAS_STRINGDATA

Q_CONSTINIT static const uint qt_meta_data_ZN13BindingEngineE[] = {

 // content:
      12,       // revision
       0,       // classname
       0,    0, // classinfo
       3,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       0,       // signalCount

 // methods: name, argc, parameters, tag, flags, initial metatype offsets
       1,    1,   32,    2, 0x02,    1 /* Public */,
       5,    0,   35,    2, 0x102,    3 /* Public | MethodIsConst  */,
       6,    1,   36,    2, 0x102,    4 /* Public | MethodIsConst  */,

 // methods: parameters
    QMetaType::Void, 0x80000000 | 3,    4,
    QMetaType::QStringList,
    0x80000000 | 7, QMetaType::QString,    8,

       0        // eod
};

Q_CONSTINIT const QMetaObject BindingEngine::staticMetaObject = { {
    QMetaObject::SuperData::link<IBindingEngine::staticMetaObject>(),
    qt_meta_stringdata_ZN13BindingEngineE.offsetsAndSizes,
    qt_meta_data_ZN13BindingEngineE,
    qt_static_metacall,
    nullptr,
    qt_incomplete_metaTypeArray<qt_meta_tag_ZN13BindingEngineE_t,
        // Q_OBJECT / Q_GADGET
        QtPrivate::TypeAndForceComplete<BindingEngine, std::true_type>,
        // method 'setDataBridge'
        QtPrivate::TypeAndForceComplete<void, std::false_type>,
        QtPrivate::TypeAndForceComplete<RuntimeDataBridge *, std::false_type>,
        // method 'bindingIds'
        QtPrivate::TypeAndForceComplete<QStringList, std::false_type>,
        // method 'bindingConfig'
        QtPrivate::TypeAndForceComplete<QVariantMap, std::false_type>,
        QtPrivate::TypeAndForceComplete<const QString &, std::false_type>
    >,
    nullptr
} };

void BindingEngine::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<BindingEngine *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->setDataBridge((*reinterpret_cast< std::add_pointer_t<RuntimeDataBridge*>>(_a[1]))); break;
        case 1: { QStringList _r = _t->bindingIds();
            if (_a[0]) *reinterpret_cast< QStringList*>(_a[0]) = std::move(_r); }  break;
        case 2: { QVariantMap _r = _t->bindingConfig((*reinterpret_cast< std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast< QVariantMap*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
}

const QMetaObject *BindingEngine::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *BindingEngine::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_ZN13BindingEngineE.stringdata0))
        return static_cast<void*>(this);
    return IBindingEngine::qt_metacast(_clname);
}

int BindingEngine::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = IBindingEngine::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 3)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 3;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 3)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 3;
    }
    return _id;
}
QT_WARNING_POP
