#include <QtQuickTest>
#include <QQmlEngine>
#include <QDir>
#include <QByteArray>

#include "asset/DesignerAssetModel.h"

// AT-03 QML 原语与状态矩阵测试（QtQuickTest）。
// 注册并使用真实 DesignerAssetModel + QRC AssetPackageSource + DesignerAssets 单例。
// 边界：QML 不读磁盘、不解析 JSON；测试在 C++ 侧加载 qrc 包并注入单例。

static DesignerAssetModel* g_assetModel = nullptr;

class At03Setup final : public QObject {
    Q_OBJECT
public:
    At03Setup()
    {
        qputenv("QML2_IMPORT_PATH", "qrc:/");
    }

public slots:
    void qmlEngineAvailable(QQmlEngine* engine)
    {
        Q_UNUSED(engine);
        if (!g_assetModel) {
            g_assetModel = new DesignerAssetModel();
            const bool ok = g_assetModel->loadFromQrc(
                QStringLiteral(":/assets/primitives/industrial-assets"));
            if (!ok) {
                qWarning("At03: cannot load industrial asset package: %s",
                         g_assetModel->errorMessage().toUtf8().constData());
            }
            qmlRegisterSingletonInstance<DesignerAssetModel>(
                "Huayan.Designer.Assets", 1, 0, "DesignerAssets", g_assetModel);
        }
    }
};

QUICK_TEST_MAIN_WITH_SETUP(at03_assets, At03Setup)

#include "tst_at03_assets.moc"
