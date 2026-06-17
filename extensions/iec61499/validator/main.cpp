/// @file main.cpp
/// @brief huayan_model_validator — IEC 61499 FB 网络静态验证器 CLI 工具
///
/// 用法:
///   huayan_model_validator <input.hy> [--format text|json]
///
/// 示例:
///   huayan_model_validator project.hy
///   huayan_model_validator project.hy --format json
///
/// 退出码: 0 = 无 ERROR 级别问题, 1 = 存在 ERROR

#include "../Serializer.h"
#include "../SIFBRegistry.h"
#include "validator.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QTextStream>

#include <cstdlib>
#include <iostream>

static void printUsage()
{
    QTextStream out(stdout);
    out << "Usage: huayan_model_validator <input.hy> [--format text|json]\n"
        << "\n"
        << "IEC 61499 FB network static validator.\n"
        << "\n"
        << "Options:\n"
        << "  --format text   Human-readable output (default)\n"
        << "  --format json   JSON output\n"
        << "\n"
        << "Exit codes:\n"
        << "  0  No errors found\n"
        << "  1  One or more errors found\n";
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    const QStringList args = QCoreApplication::arguments();
    if (args.size() < 2) {
        printUsage();
        return 0;
    }

    const QString inputFile = args[1];
    QString format = QStringLiteral("text");

    for (int i = 2; i < args.size(); ++i) {
        if (args[i] == QStringLiteral("--format") && i + 1 < args.size()) {
            format = args[++i].toLower();
        }
    }

    if (format != QStringLiteral("text") && format != QStringLiteral("json")) {
        QTextStream(stderr) << "Error: Invalid format '" << format
                            << "'. Use 'text' or 'json'.\n";
        return 1;
    }

    // 读取 .hy 文件 (JSON 格式)
    QFile file(inputFile);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream(stderr) << "Error: Cannot open file '" << inputFile
                            << "': " << file.errorString() << "\n";
        return 1;
    }

    const QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        QTextStream(stderr) << "Error: Invalid JSON in '" << inputFile
                            << "': " << parseError.errorString() << "\n";
        return 1;
    }

    // 反序列化
    DeviceModel *model = Serializer::deserialize(doc);
    if (!model) {
        QTextStream(stderr) << "Error: Failed to deserialize '" << inputFile
                            << "'\n";
        return 1;
    }

    // 注册 SIFB 类型（SIFB 验证需要）
    SIFBRegistry::registerPredefinedTypes();

    // 运行验证器
    ValidationResult result = Validator::validate(*model);

    // 输出结果
    if (format == QStringLiteral("json")) {
        QTextStream(stdout) << QJsonDocument(result.toJson())
                                   .toJson(QJsonDocument::Indented)
                            << "\n";
    } else {
        QTextStream(stdout) << result.toText();
    }

    delete model;
    return result.hasErrors() ? 1 : 0;
}
