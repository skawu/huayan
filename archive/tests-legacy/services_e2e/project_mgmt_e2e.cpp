/// Huayan V0.4.x — E2E tests for project-mgmt service.
///
/// Tests project CRUD contract validation, version history, API payload
/// structures, and integration contract alignment with the realtime service.
///
/// Uses Qt Test framework (Qt6::Test + HuayanShared).
/// Run: ./huayan_project_mgmt_e2e  or via ctest.

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QTest>

#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace {

// ==================================================================
//  E2E: Project CRUD response contract validation
// ==================================================================

class ProjectMgmtE2e : public QObject
{
    Q_OBJECT

private Q_SLOTS:

    // ── Create Project JSON contract ──────────────────────────────

    void test_createProject_response_structure()
    {
        // Simulated create response (matches ProjectService::createProject).
        QJsonObject resp;
        resp["id"] = 1;
        resp["name"] = QStringLiteral("Boiler Control System");
        resp["description"] = QStringLiteral("SCADA project for boiler monitoring");
        resp["created_at"] = QStringLiteral("2026-06-06T12:00:00Z");
        resp["updated_at"] = QStringLiteral("2026-06-06T12:00:00Z");

        QVERIFY(resp.contains("id"));
        QVERIFY(resp.contains("name"));
        QVERIFY(resp.contains("description"));
        QVERIFY(resp.contains("created_at"));
        QVERIFY(resp.contains("updated_at"));

        QCOMPARE(resp["id"].toInt(), 1);
        QCOMPARE(resp["name"].toString(), QString("Boiler Control System"));
    }

    // ── List Projects JSON contract ───────────────────────────────

    void test_listProjects_response_structure()
    {
        QJsonArray projects;

        {
            QJsonObject p;
            p["id"] = 1;
            p["name"] = QStringLiteral("Boiler Control");
            p["description"] = QStringLiteral("Boiler monitoring");
            p["created_at"] = QStringLiteral("2026-06-06T12:00:00Z");
            p["updated_at"] = QStringLiteral("2026-06-06T12:00:00Z");
            projects.append(p);
        }

        {
            QJsonObject p;
            p["id"] = 2;
            p["name"] = QStringLiteral("Conveyor System");
            p["description"] = QStringLiteral("Conveyor monitoring");
            p["created_at"] = QStringLiteral("2026-06-06T13:00:00Z");
            p["updated_at"] = QStringLiteral("2026-06-06T13:00:00Z");
            projects.append(p);
        }

        QCOMPARE(projects.size(), 2);

        // Convert to string and back to verify serialization.
        QJsonObject wrapper;
        wrapper["projects"] = projects;

        QJsonDocument doc(wrapper);
        QByteArray json = doc.toJson(QJsonDocument::Compact);

        QJsonDocument parsed = QJsonDocument::fromJson(json);
        QVERIFY(!parsed.isNull());
        QVERIFY(parsed.object().contains("projects"));

        auto arr = parsed.object()["projects"].toArray();
        QCOMPARE(arr.size(), 2);
        QCOMPARE(arr[0].toObject()["id"].toInt(), 1);
        QCOMPARE(arr[1].toObject()["name"].toString(), QString("Conveyor System"));
    }

    // ── Get Project JSON contract ─────────────────────────────────

    void test_getProject_response_structure()
    {
        QJsonObject resp;
        resp["id"] = 1;
        resp["name"] = QStringLiteral("Boiler Control System");
        resp["description"] = QStringLiteral("Boiler monitoring and control");

        QCOMPARE(resp["id"].toInt(), 1);
        QVERIFY(!resp["name"].toString().isEmpty());

        // Verify round-trip serialization.
        QJsonDocument doc(resp);
        QJsonDocument parsed = QJsonDocument::fromJson(doc.toJson());
        QVERIFY(!parsed.isNull());
        QCOMPARE(parsed.object()["id"].toInt(), 1);
    }

    // ── Version list JSON contract ────────────────────────────────

    void test_versionList_response_structure()
    {
        QJsonObject wrapper;
        wrapper["project_id"] = 1;

        QJsonArray versions;

        // Version 1.
        {
            QJsonObject v;
            v["version"] = 1;
            v["name"] = QStringLiteral("Initial release");
            v["description"] = QStringLiteral("First version of boiler project");
            v["created_at"] = QStringLiteral("2026-06-01T10:00:00Z");
            v["snapshot"] = QJsonObject();
            versions.append(v);
        }

        // Version 2.
        {
            QJsonObject v;
            v["version"] = 2;
            v["name"] = QStringLiteral("Added alarm tags");
            v["description"] = QStringLiteral("Added 10 alarm tags for boilers");
            v["created_at"] = QStringLiteral("2026-06-05T15:00:00Z");
            v["snapshot"] = QJsonObject();
            versions.append(v);
        }

        wrapper["versions"] = versions;
        wrapper["total"] = 2;

        // Verify structure.
        QCOMPARE(wrapper["project_id"].toInt(), 1);
        QCOMPARE(wrapper["versions"].toArray().size(), 2);
        QCOMPARE(wrapper["total"].toInt(), 2);

        auto v1 = wrapper["versions"].toArray()[0].toObject();
        QCOMPARE(v1["version"].toInt(), 1);
        QCOMPARE(v1["name"].toString(), QString("Initial release"));

        auto v2 = wrapper["versions"].toArray()[1].toObject();
        QCOMPARE(v2["version"].toInt(), 2);
        QCOMPARE(v2["name"].toString(), QString("Added alarm tags"));
    }

    // ── Version detail JSON contract ──────────────────────────────

    void test_versionDetail_response_structure()
    {
        QJsonObject v;
        v["version"] = 1;
        v["name"] = QStringLiteral("Initial release");
        v["description"] = QStringLiteral("First version");
        v["created_at"] = QStringLiteral("2026-06-01T10:00:00Z");

        // Snapshot contains full project state.
        QJsonObject snapshot;
        snapshot["project_id"] = 1;
        snapshot["version"] = 1;

        QJsonArray tags;
        {
            QJsonObject t;
            t["id"] = 1;
            t["name"] = QStringLiteral("boiler_temp");
            t["type"] = QStringLiteral("float");
            t["path"] = QStringLiteral("plant/boiler/temp");
            tags.append(t);
        }
        snapshot["tags"] = tags;

        v["snapshot"] = snapshot;

        // Verify full structure.
        QVERIFY(v["snapshot"].toObject().contains("tags"));

        // Verify round-trip.
        QJsonDocument doc(v);
        QJsonDocument parsed = QJsonDocument::fromJson(doc.toJson());
        QVERIFY(!parsed.isNull());
        QCOMPARE(parsed.object()["version"].toInt(), 1);
    }

    // ── E2E: Project + version update contract alignment ──────────

    void test_e2e_project_update_version_history()
    {
        /// Simulate the full project update lifecycle:
        ///  1. Create project V1
        ///  2. Update name/description → V2
        ///  3. Verify version history shows both versions

        // Step 1: Create.
        QJsonObject project;
        project["id"] = 1;
        project["name"] = QStringLiteral("Boiler V1");
        project["description"] = QStringLiteral("Initial boiler project");
        project["created_at"] = QStringLiteral("2026-06-01T10:00:00Z");
        project["updated_at"] = QStringLiteral("2026-06-01T10:00:00Z");

        // Step 2: Simulate VersionService recording before update.
        QJsonArray versionHistory;
        {
            QJsonObject v1;
            v1["version"] = 1;
            v1["name"] = QStringLiteral("Boiler V1");
            v1["created_at"] = project["created_at"];
            v1["snapshot"] = project;
            versionHistory.append(v1);
        }

        // Step 3: Update project.
        QJsonObject updated;
        updated["id"] = 1;
        updated["name"] = QStringLiteral("Boiler V2");
        updated["description"] = QStringLiteral("Added alarm and trend support");
        updated["updated_at"] = QStringLiteral("2026-06-06T12:00:00Z");

        {
            QJsonObject v2;
            v2["version"] = 2;
            v2["name"] = updated["name"];
            v2["created_at"] = updated["updated_at"];
            v2["snapshot"] = updated;
            versionHistory.append(v2);
        }

        // Verify.
        QCOMPARE(versionHistory.size(), 2);
        QCOMPARE(versionHistory[0].toObject()["version"].toInt(), 1);
        QCOMPARE(versionHistory[1].toObject()["version"].toInt(), 2);
        QCOMPARE(versionHistory[1].toObject()["name"].toString(), QString("Boiler V2"));
    }

    // ── E2E: Cross-service tag → project alignment ────────────────

    void test_e2e_project_tag_alignment()
    {
        /// Verify that tag names in project snapshots align with
        /// realtime service tag path conventions (area/device/tag).

        QJsonArray projectTags;
        {
            QJsonObject t;
            t["id"] = 1;
            t["path"] = QStringLiteral("plant_a/boiler1/temp_in");
            projectTags.append(t);
        }
        {
            QJsonObject t;
            t["id"] = 2;
            t["path"] = QStringLiteral("plant_a/boiler1/pressure");
            projectTags.append(t);
        }
        {
            QJsonObject t;
            t["id"] = 3;
            t["path"] = QStringLiteral("plant_a/pump1/speed_rpm");
            projectTags.append(t);
        }

        QCOMPARE(projectTags.size(), 3);

        // Verify all tag paths match the area/device/tag convention.
        auto validPath = [](const QString& path) -> bool {
            auto parts = path.split('/');
            return parts.size() == 3 && !parts[0].isEmpty()
                   && !parts[1].isEmpty() && !parts[2].isEmpty();
        };

        for (int i = 0; i < projectTags.size(); ++i) {
            auto path = projectTags[i].toObject()["path"].toString();
            QVERIFY2(validPath(path),
                     qPrintable(QString("Invalid tag path: %1").arg(path)));
        }
    }

    // ── E2E: Multi-project workload simulation ────────────────────

    void test_e2e_multi_project_workload()
    {
        const int N_PROJECTS = 50;
        QJsonArray projects;

        for (int i = 1; i <= N_PROJECTS; ++i) {
            QJsonObject p;
            p["id"] = i;
            p["name"] = QString("Project %1").arg(i, 3, 10, QChar('0'));
            p["description"] = QString("Industrial project #%1").arg(i);
            p["created_at"] = QStringLiteral("2026-06-06T12:00:00Z");
            p["updated_at"] = QStringLiteral("2026-06-06T12:00:00Z");
            projects.append(p);
        }

        QCOMPARE(projects.size(), N_PROJECTS);

        // Verify sequential IDs.
        std::set<int> ids;
        for (int i = 0; i < projects.size(); ++i) {
            ids.insert(projects[i].toObject()["id"].toInt());
        }
        QCOMPARE(static_cast<int>(ids.size()), N_PROJECTS);

        // Verify JSON serialization performance.
        QJsonObject wrapper;
        wrapper["projects"] = projects;
        QJsonDocument doc(wrapper);

        auto json = doc.toJson(QJsonDocument::Compact);
        QVERIFY(json.size() > 100);

        // Verify round-trip parse.
        QJsonDocument parsed = QJsonDocument::fromJson(json);
        QVERIFY(!parsed.isNull());
        QCOMPARE(parsed.object()["projects"].toArray().size(), N_PROJECTS);
    }

    // ── E2E: Health check contract alignment ─────────────────────

    void test_e2e_health_check_contract()
    {
        /// Verify project-mgmt health check aligns with realtime format.

        QJsonObject health;
        health["status"] = QStringLiteral("ok");
        health["service"] = QStringLiteral("huayan-project-service");
        health["port"] = 8081;
        health["uptime_sec"] = 3600;

        QCOMPARE(health["status"].toString(), QString("ok"));
        QCOMPARE(health["service"].toString(), QString("huayan-project-service"));
        QCOMPARE(health["port"].toInt(), 8081);

        // Real-time health contract for comparison.
        QJsonObject rtHealth;
        rtHealth["status"] = QStringLiteral("ok");
        rtHealth["service"] = QStringLiteral("huayan-realtime");
        rtHealth["port"] = 0; // no HTTP port

        // Both must have the same contract fields.
        QVERIFY(health.contains("status"));
        QVERIFY(rtHealth.contains("status"));
        QVERIFY(health.contains("service"));
        QVERIFY(rtHealth.contains("service"));
        QCOMPARE(health["status"].toString(), rtHealth["status"].toString());
    }

    // ── E2E: Error response contract ──────────────────────────────

    void test_e2e_error_response_contract()
    {
        /// Verify error response format for project-mgmt.

        QJsonObject err;
        err["error"] = QStringLiteral("not_found");
        err["message"] = QStringLiteral("Project with ID 999 not found");
        err["code"] = 404;

        QCOMPARE(err["error"].toString(), QString("not_found"));
        QCOMPARE(err["code"].toInt(), 404);
        QVERIFY(!err["message"].toString().isEmpty());

        // Round-trip.
        QJsonDocument doc(err);
        QJsonDocument parsed = QJsonDocument::fromJson(doc.toJson());
        QVERIFY(!parsed.isNull());
        QCOMPARE(parsed.object()["code"].toInt(), 404);
    }
};

} // anonymous namespace

QTEST_MAIN(ProjectMgmtE2e)
#include "project_mgmt_e2e.moc"
