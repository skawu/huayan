#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QUndoStack>
#include <QUndoCommand>
#include <QPointF>

class FBNetwork;
class FunctionBlock;

/// @brief FB 画布控制器
///
/// 桥接 IEC 61499 FBNetwork 模型与 QML FBCanvasItem 之间。
/// 管理功能块实例、连接关系和撤销/重做栈。
///
/// 使用方式（QML）：
/// @code
///   canvasController.addFunctionBlock("E_CYCLE", "BASIC", ...)
///   canvasController.removeFunctionBlock("FB_1")
///   canvasController.addConnection("FB_1", "EO", "FB_2", "EI", "event")
///   canvasController.undo()
///   canvasController.redo()
/// @endcode
class CanvasController : public QObject {
    Q_OBJECT
    /// @brief 功能块实例列表（QVariantList of QVariantMap）
    Q_PROPERTY(QVariantList functionBlocks READ functionBlocks NOTIFY functionBlocksChanged)
    /// @brief 连接列表（QVariantList of QVariantMap）
    Q_PROPERTY(QVariantList connections READ connections NOTIFY connectionsChanged)
    /// @brief 选中功能块索引
    Q_PROPERTY(int selectedFBIndex READ selectedFBIndex WRITE setSelectedFBIndex NOTIFY selectedFBChanged)
    /// @brief 是否可以撤销
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoStackChanged)
    /// @brief 是否可以重做
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoStackChanged)

public:
    explicit CanvasController(QObject *parent = nullptr);
    ~CanvasController() override;

    // ── 属性访问器 ──
    QVariantList functionBlocks() const { return m_functionBlocks; }
    QVariantList connections() const { return m_connections; }
    int selectedFBIndex() const { return m_selectedFBIndex; }
    void setSelectedFBIndex(int index);
    bool canUndo() const { return m_undoStack.canUndo(); }
    bool canRedo() const { return m_undoStack.canRedo(); }

    // ── 功能块操作 ──
    /// @brief 添加功能块到画布
    Q_INVOKABLE void addFunctionBlock(const QString &fbName, const QString &fbType,
                                       const QVariantList &eventInputs = {},
                                       const QVariantList &eventOutputs = {},
                                       const QVariantList &dataInputs = {},
                                       const QVariantList &dataOutputs = {},
                                       qreal x = 100, qreal y = 100);
    /// @brief 移除功能块（按名称）
    Q_INVOKABLE void removeFunctionBlock(const QString &fbName);
    /// @brief 移动功能块到新位置
    Q_INVOKABLE void moveFunctionBlock(const QString &fbName, qreal newX, qreal newY);

    // ── 连接操作 ──
    /// @brief 添加连接
    Q_INVOKABLE void addConnection(const QString &sourceBlock, const QString &sourcePort,
                                    const QString &targetBlock, const QString &targetPort,
                                    const QString &connType);
    /// @brief 移除连接（按索引）
    Q_INVOKABLE void removeConnection(int index);

    // ── 撤销/重做 ──
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // ── 清空 ──
    Q_INVOKABLE void clearAll();

    // ── 序列化 ──
    Q_INVOKABLE QString saveToJson() const;
    Q_INVOKABLE bool loadFromJson(const QString &jsonStr);

    // ── 获取端口位置（QML 辅助） ──
    Q_INVOKABLE QPointF portPosition(const QString &fbName, const QString &portName,
                                     const QString &direction) const;

signals:
    void functionBlocksChanged();
    void connectionsChanged();
    void selectedFBChanged();
    void undoStackChanged();
    void errorMessage(const QString &message);

private:
    /// @brief QUndoCommand 基类 — 功能块添加
    class AddFBCommand : public QUndoCommand {
    public:
        AddFBCommand(CanvasController *controller, const QVariantMap &fbData,
                     qreal x, qreal y, QUndoCommand *parent = nullptr);
        void undo() override;
        void redo() override;
    private:
        CanvasController *m_controller;
        QVariantMap m_fbData;
        qreal m_x, m_y;
        int m_index;
    };

    /// @brief QUndoCommand — 功能块移除
    class RemoveFBCommand : public QUndoCommand {
    public:
        RemoveFBCommand(CanvasController *controller, int index,
                        QUndoCommand *parent = nullptr);
        void undo() override;
        void redo() override;
    private:
        CanvasController *m_controller;
        QVariantMap m_fbData;
        int m_index;
    };

    /// @brief QUndoCommand — 功能块移动
    class MoveFBCommand : public QUndoCommand {
    public:
        MoveFBCommand(CanvasController *controller, const QString &fbName,
                      qreal oldX, qreal oldY, qreal newX, qreal newY,
                      QUndoCommand *parent = nullptr);
        void undo() override;
        void redo() override;
        int id() const override { return 1001; }
        bool mergeWith(const QUndoCommand *other) override;
    private:
        CanvasController *m_controller;
        QString m_fbName;
        qreal m_oldX, m_oldY;
        qreal m_newX, m_newY;
    };

    /// @brief QUndoCommand — 连接添加
    class AddConnectionCommand : public QUndoCommand {
    public:
        AddConnectionCommand(CanvasController *controller,
                             const QVariantMap &connData,
                             QUndoCommand *parent = nullptr);
        void undo() override;
        void redo() override;
    private:
        CanvasController *m_controller;
        QVariantMap m_connData;
        int m_index;
    };

    /// @brief QUndoCommand — 连接移除
    class RemoveConnectionCommand : public QUndoCommand {
    public:
        RemoveConnectionCommand(CanvasController *controller, int index,
                                QUndoCommand *parent = nullptr);
        void undo() override;
        void redo() override;
    private:
        CanvasController *m_controller;
        QVariantMap m_connData;
        int m_index;
    };

    QVariantList m_functionBlocks;
    QVariantList m_connections;
    QUndoStack m_undoStack;
    int m_selectedFBIndex = -1;

    friend class AddFBCommand;
    friend class RemoveFBCommand;
    friend class MoveFBCommand;
    friend class AddConnectionCommand;
    friend class RemoveConnectionCommand;
};
