#include "CanvasController.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointF>
#include <QVariantMap>

// ══════════════════════════════════════════════════════════════════════════════
// CanvasController — 构造 / 析构
// ══════════════════════════════════════════════════════════════════════════════

CanvasController::CanvasController(QObject *parent)
    : QObject(parent)
{
    m_undoStack.setUndoLimit(100);
    connect(&m_undoStack, &QUndoStack::canUndoChanged, this, &CanvasController::undoStackChanged);
    connect(&m_undoStack, &QUndoStack::canRedoChanged, this, &CanvasController::undoStackChanged);
}

CanvasController::~CanvasController() = default;

// ══════════════════════════════════════════════════════════════════════════════
// 属性设置器
// ══════════════════════════════════════════════════════════════════════════════

void CanvasController::setSelectedFBIndex(int index)
{
    if (m_selectedFBIndex != index) {
        m_selectedFBIndex = index;
        emit selectedFBChanged();
    }
}

// ══════════════════════════════════════════════════════════════════════════════
// 功能块操作
// ══════════════════════════════════════════════════════════════════════════════

void CanvasController::addFunctionBlock(const QString &fbName, const QString &fbType,
                                         const QVariantList &eventInputs,
                                         const QVariantList &eventOutputs,
                                         const QVariantList &dataInputs,
                                         const QVariantList &dataOutputs,
                                         qreal x, qreal y)
{
    QVariantMap fbData;
    fbData["fbName"] = fbName;
    fbData["fbType"] = fbType;
    fbData["eventInputs"] = eventInputs;
    fbData["eventOutputs"] = eventOutputs;
    fbData["dataInputs"] = dataInputs;
    fbData["dataOutputs"] = dataOutputs;

    m_undoStack.push(new AddFBCommand(this, fbData, x, y));
}

void CanvasController::removeFunctionBlock(const QString &fbName)
{
    // Find index by name
    for (int i = 0; i < m_functionBlocks.size(); ++i) {
        QVariantMap fb = m_functionBlocks[i].toMap();
        if (fb.value("fbName").toString() == fbName) {
            m_undoStack.push(new RemoveFBCommand(this, i));
            return;
        }
    }
    emit errorMessage(tr("未找到功能块: %1").arg(fbName));
}

void CanvasController::moveFunctionBlock(const QString &fbName, qreal newX, qreal newY)
{
    // Find current position
    for (int i = 0; i < m_functionBlocks.size(); ++i) {
        QVariantMap fb = m_functionBlocks[i].toMap();
        if (fb.value("fbName").toString() == fbName) {
            qreal oldX = fb.value("x", 0.0).toReal();
            qreal oldY = fb.value("y", 0.0).toReal();
            m_undoStack.push(new MoveFBCommand(this, fbName, oldX, oldY, newX, newY));
            return;
        }
    }
}

// ══════════════════════════════════════════════════════════════════════════════
// 连接操作
// ══════════════════════════════════════════════════════════════════════════════

void CanvasController::addConnection(const QString &sourceBlock, const QString &sourcePort,
                                      const QString &targetBlock, const QString &targetPort,
                                      const QString &connType)
{
    // Compute port positions from function block positions
    qreal srcX = 0, srcY = 0, tgtX = 0, tgtY = 0;
    bool srcFound = false, tgtFound = false;

    for (const auto &fbVar : m_functionBlocks) {
        QVariantMap fb = fbVar.toMap();
        QString name = fb.value("fbName").toString();

        if (name == sourceBlock) {
            srcX = fb.value("x", 0.0).toReal() + 160;  // right edge (output)
            srcY = fb.value("y", 0.0).toReal() + 50;
            srcFound = true;
        }
        if (name == targetBlock) {
            tgtX = fb.value("x", 0.0).toReal();          // left edge (input)
            tgtY = fb.value("y", 0.0).toReal() + 50;
            tgtFound = true;
        }
    }

    if (!srcFound || !tgtFound) {
        emit errorMessage(tr("连接失败：找不到源或目标功能块"));
        return;
    }

    QVariantMap connData;
    connData["type"] = connType;
    connData["x1"] = srcX;
    connData["y1"] = srcY;
    connData["x2"] = tgtX;
    connData["y2"] = tgtY;
    connData["sourceBlock"] = sourceBlock;
    connData["sourcePort"] = sourcePort;
    connData["targetBlock"] = targetBlock;
    connData["targetPort"] = targetPort;

    m_undoStack.push(new AddConnectionCommand(this, connData));
}

void CanvasController::removeConnection(int index)
{
    if (index >= 0 && index < m_connections.size()) {
        m_undoStack.push(new RemoveConnectionCommand(this, index));
    }
}

// ══════════════════════════════════════════════════════════════════════════════
// 撤销 / 重做
// ══════════════════════════════════════════════════════════════════════════════

void CanvasController::undo()
{
    if (m_undoStack.canUndo())
        m_undoStack.undo();
}

void CanvasController::redo()
{
    if (m_undoStack.canRedo())
        m_undoStack.redo();
}

// ══════════════════════════════════════════════════════════════════════════════
// 清空
// ══════════════════════════════════════════════════════════════════════════════

void CanvasController::clearAll()
{
    m_undoStack.clear();
    m_functionBlocks.clear();
    m_connections.clear();
    m_selectedFBIndex = -1;
    emit functionBlocksChanged();
    emit connectionsChanged();
    emit selectedFBChanged();
}

// ══════════════════════════════════════════════════════════════════════════════
// 序列化
// ══════════════════════════════════════════════════════════════════════════════

QString CanvasController::saveToJson() const
{
    QJsonObject root;
    QJsonArray fbArr, connArr;

    for (const auto &fbVar : m_functionBlocks) {
        QVariantMap fb = fbVar.toMap();
        QJsonObject fbObj;
        fbObj["fbName"] = fb.value("fbName").toString();
        fbObj["fbType"] = fb.value("fbType").toString();
        fbObj["x"] = fb.value("x", 0).toDouble();
        fbObj["y"] = fb.value("y", 0).toDouble();

        auto writePorts = [](const QVariantList &ports) {
            QJsonArray arr;
            for (const auto &p : ports) {
                QVariantMap pm = p.toMap();
                QJsonObject po;
                po["name"] = pm.value("name").toString();
                po["isInput"] = pm.value("isInput", true).toBool();
                if (pm.contains("dataType"))
                    po["dataType"] = pm.value("dataType").toString();
                arr.append(po);
            }
            return arr;
        };

        fbObj["eventInputs"] = writePorts(fb.value("eventInputs").toList());
        fbObj["eventOutputs"] = writePorts(fb.value("eventOutputs").toList());
        fbObj["dataInputs"] = writePorts(fb.value("dataInputs").toList());
        fbObj["dataOutputs"] = writePorts(fb.value("dataOutputs").toList());
        fbArr.append(fbObj);
    }

    for (const auto &connVar : m_connections) {
        QVariantMap conn = connVar.toMap();
        QJsonObject connObj;
        connObj["type"] = conn.value("type").toString();
        connObj["x1"] = conn.value("x1", 0).toDouble();
        connObj["y1"] = conn.value("y1", 0).toDouble();
        connObj["x2"] = conn.value("x2", 0).toDouble();
        connObj["y2"] = conn.value("y2", 0).toDouble();
        connObj["sourceBlock"] = conn.value("sourceBlock").toString();
        connObj["sourcePort"] = conn.value("sourcePort").toString();
        connObj["targetBlock"] = conn.value("targetBlock").toString();
        connObj["targetPort"] = conn.value("targetPort").toString();
        connArr.append(connObj);
    }

    root["functionBlocks"] = fbArr;
    root["connections"] = connArr;

    QJsonDocument doc(root);
    return QString::fromUtf8(doc.toJson(QJsonDocument::Indented));
}

bool CanvasController::loadFromJson(const QString &jsonStr)
{
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(jsonStr.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError) {
        emit errorMessage(tr("JSON 解析失败: %1").arg(error.errorString()));
        return false;
    }

    clearAll();

    QJsonObject root = doc.object();
    QJsonArray fbArr = root.value("functionBlocks").toArray();
    QJsonArray connArr = root.value("connections").toArray();

    for (const auto &fbVal : fbArr) {
        QJsonObject fbObj = fbVal.toObject();
        QVariantMap fb;
        fb["fbName"] = fbObj.value("fbName").toString();
        fb["fbType"] = fbObj.value("fbType").toString();
        fb["x"] = fbObj.value("x").toDouble(100);
        fb["y"] = fbObj.value("y").toDouble(100);

        auto readPorts = [](const QJsonArray &arr) {
            QVariantList ports;
            for (const auto &v : arr) {
                QJsonObject po = v.toObject();
                QVariantMap pm;
                pm["name"] = po.value("name").toString();
                pm["isInput"] = po.value("isInput").toBool(true);
                if (po.contains("dataType"))
                    pm["dataType"] = po.value("dataType").toString();
                ports.append(pm);
            }
            return ports;
        };

        fb["eventInputs"] = readPorts(fbObj.value("eventInputs").toArray());
        fb["eventOutputs"] = readPorts(fbObj.value("eventOutputs").toArray());
        fb["dataInputs"] = readPorts(fbObj.value("dataInputs").toArray());
        fb["dataOutputs"] = readPorts(fbObj.value("dataOutputs").toArray());

        m_functionBlocks.append(fb);
    }

    for (const auto &connVal : connArr) {
        QJsonObject connObj = connVal.toObject();
        QVariantMap conn;
        conn["type"] = connObj.value("type").toString("event");
        conn["x1"] = connObj.value("x1").toDouble();
        conn["y1"] = connObj.value("y1").toDouble();
        conn["x2"] = connObj.value("x2").toDouble();
        conn["y2"] = connObj.value("y2").toDouble();
        conn["sourceBlock"] = connObj.value("sourceBlock").toString();
        conn["sourcePort"] = connObj.value("sourcePort").toString();
        conn["targetBlock"] = connObj.value("targetBlock").toString();
        conn["targetPort"] = connObj.value("targetPort").toString();
        m_connections.append(conn);
    }

    emit functionBlocksChanged();
    emit connectionsChanged();
    return true;
}

// ══════════════════════════════════════════════════════════════════════════════
// 端口位置辅助
// ══════════════════════════════════════════════════════════════════════════════

QPointF CanvasController::portPosition(const QString &fbName, const QString &portName,
                                        const QString &direction) const
{
    for (const auto &fbVar : m_functionBlocks) {
        QVariantMap fb = fbVar.toMap();
        if (fb.value("fbName").toString() == fbName) {
            qreal bx = fb.value("x", 0.0).toReal();
            qreal by = fb.value("y", 0.0).toReal();

            // Count ports to find vertical offset
            auto countPorts = [&portName](const QVariantList &ports) -> int {
                for (int i = 0; i < ports.size(); ++i) {
                    QVariantMap p = ports[i].toMap();
                    if (p.value("name").toString() == portName)
                        return i;
                }
                return -1;
            };

            int portIdx = -1;
            if (direction == "input") {
                portIdx = countPorts(fb.value("dataInputs").toList());
                if (portIdx < 0) portIdx = countPorts(fb.value("eventInputs").toList());
                return QPointF(bx, by + 40 + portIdx * 18);
            } else {
                portIdx = countPorts(fb.value("dataOutputs").toList());
                if (portIdx < 0) portIdx = countPorts(fb.value("eventOutputs").toList());
                return QPointF(bx + 160, by + 40 + portIdx * 18);
            }
        }
    }
    return QPointF();
}

// ══════════════════════════════════════════════════════════════════════════════
// QUndoCommand — AddFBCommand
// ══════════════════════════════════════════════════════════════════════════════

CanvasController::AddFBCommand::AddFBCommand(CanvasController *controller,
                                              const QVariantMap &fbData,
                                              qreal x, qreal y,
                                              QUndoCommand *parent)
    : QUndoCommand(parent)
    , m_controller(controller)
    , m_fbData(fbData)
    , m_x(x), m_y(y)
    , m_index(-1)
{
    setText(QObject::tr("添加功能块 %1").arg(fbData.value("fbName").toString()));
}

void CanvasController::AddFBCommand::undo()
{
    m_index = -1;
    if (!m_controller->m_functionBlocks.isEmpty()) {
        m_controller->m_functionBlocks.removeLast();
        m_controller->m_selectedFBIndex = -1;
        emit m_controller->functionBlocksChanged();
        emit m_controller->selectedFBChanged();
    }
}

void CanvasController::AddFBCommand::redo()
{
    QVariantMap fb = m_fbData;
    fb["x"] = m_x;
    fb["y"] = m_y;
    m_controller->m_functionBlocks.append(fb);
    m_controller->m_selectedFBIndex = m_controller->m_functionBlocks.size() - 1;
    emit m_controller->functionBlocksChanged();
    emit m_controller->selectedFBChanged();
}

// ══════════════════════════════════════════════════════════════════════════════
// QUndoCommand — RemoveFBCommand
// ══════════════════════════════════════════════════════════════════════════════

CanvasController::RemoveFBCommand::RemoveFBCommand(CanvasController *controller,
                                                    int index,
                                                    QUndoCommand *parent)
    : QUndoCommand(parent)
    , m_controller(controller)
    , m_index(index)
{
    if (index >= 0 && index < controller->m_functionBlocks.size())
        m_fbData = controller->m_functionBlocks[index].toMap();
    setText(QObject::tr("移除功能块 %1").arg(m_fbData.value("fbName").toString()));
}

void CanvasController::RemoveFBCommand::undo()
{
    // Re-insert at original position
    if (m_index >= 0 && m_index <= m_controller->m_functionBlocks.size()) {
        m_controller->m_functionBlocks.insert(m_index, m_fbData);
        emit m_controller->functionBlocksChanged();
    }
}

void CanvasController::RemoveFBCommand::redo()
{
    if (m_index >= 0 && m_index < m_controller->m_functionBlocks.size()) {
        m_controller->m_functionBlocks.removeAt(m_index);
        emit m_controller->functionBlocksChanged();
    }
}

// ══════════════════════════════════════════════════════════════════════════════
// QUndoCommand — MoveFBCommand
// ══════════════════════════════════════════════════════════════════════════════

CanvasController::MoveFBCommand::MoveFBCommand(CanvasController *controller,
                                                const QString &fbName,
                                                qreal oldX, qreal oldY,
                                                qreal newX, qreal newY,
                                                QUndoCommand *parent)
    : QUndoCommand(parent)
    , m_controller(controller)
    , m_fbName(fbName)
    , m_oldX(oldX), m_oldY(oldY)
    , m_newX(newX), m_newY(newY)
{
    setText(QObject::tr("移动功能块 %1").arg(fbName));
}

void CanvasController::MoveFBCommand::undo()
{
    for (int i = 0; i < m_controller->m_functionBlocks.size(); ++i) {
        QVariantMap fb = m_controller->m_functionBlocks[i].toMap();
        if (fb.value("fbName").toString() == m_fbName) {
            fb["x"] = m_oldX;
            fb["y"] = m_oldY;
            m_controller->m_functionBlocks[i] = fb;
            emit m_controller->functionBlocksChanged();
            return;
        }
    }
}

void CanvasController::MoveFBCommand::redo()
{
    for (int i = 0; i < m_controller->m_functionBlocks.size(); ++i) {
        QVariantMap fb = m_controller->m_functionBlocks[i].toMap();
        if (fb.value("fbName").toString() == m_fbName) {
            fb["x"] = m_newX;
            fb["y"] = m_newY;
            m_controller->m_functionBlocks[i] = fb;
            emit m_controller->functionBlocksChanged();
            return;
        }
    }
}

bool CanvasController::MoveFBCommand::mergeWith(const QUndoCommand *other)
{
    const MoveFBCommand *cmd = dynamic_cast<const MoveFBCommand *>(other);
    if (!cmd || cmd->m_fbName != m_fbName)
        return false;
    m_newX = cmd->m_newX;
    m_newY = cmd->m_newY;
    return true;
}

// ══════════════════════════════════════════════════════════════════════════════
// QUndoCommand — AddConnectionCommand
// ══════════════════════════════════════════════════════════════════════════════

CanvasController::AddConnectionCommand::AddConnectionCommand(CanvasController *controller,
                                                              const QVariantMap &connData,
                                                              QUndoCommand *parent)
    : QUndoCommand(parent)
    , m_controller(controller)
    , m_connData(connData)
    , m_index(-1)
{
    setText(QObject::tr("添加 %1 连接").arg(connData.value("type").toString()));
}

void CanvasController::AddConnectionCommand::undo()
{
    if (!m_controller->m_connections.isEmpty()) {
        m_controller->m_connections.removeLast();
        emit m_controller->connectionsChanged();
    }
}

void CanvasController::AddConnectionCommand::redo()
{
    m_controller->m_connections.append(m_connData);
    emit m_controller->connectionsChanged();
}

// ══════════════════════════════════════════════════════════════════════════════
// QUndoCommand — RemoveConnectionCommand
// ══════════════════════════════════════════════════════════════════════════════

CanvasController::RemoveConnectionCommand::RemoveConnectionCommand(CanvasController *controller,
                                                                    int index,
                                                                    QUndoCommand *parent)
    : QUndoCommand(parent)
    , m_controller(controller)
    , m_index(index)
{
    if (index >= 0 && index < controller->m_connections.size())
        m_connData = controller->m_connections[index].toMap();
    setText(QObject::tr("移除连接"));
}

void CanvasController::RemoveConnectionCommand::undo()
{
    if (m_index >= 0 && m_index <= m_controller->m_connections.size()) {
        m_controller->m_connections.insert(m_index, m_connData);
        emit m_controller->connectionsChanged();
    }
}

void CanvasController::RemoveConnectionCommand::redo()
{
    if (m_index >= 0 && m_index < m_controller->m_connections.size()) {
        m_controller->m_connections.removeAt(m_index);
        emit m_controller->connectionsChanged();
    }
}
