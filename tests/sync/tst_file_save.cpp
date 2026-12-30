#include "testing.h"

#include <QRegularExpression>

#include <sys/resource.h>

#include <csignal>
#include <thread>

using namespace wombat;

namespace
{

EditResult prioritize(TodoLine &line)
{
    return setPriority(line, 'A');
}

}

class TstFileSave : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void ownWriteIsReportedOnceAsLocal()
    {
        // spec: file-sync/Own writes are not external changes
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QSignalSpy spy(&file, &TodoFile::changed);
        QCOMPARE(file.edit({0, "one"}, prioritize), SaveResult::Saved);
        QTest::qWait(600);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.first().first().value<ChangeOrigin>(), ChangeOrigin::Local);
        QCOMPARE(testing::contentOf(file), QByteArray("(A) one\n"));
        QCOMPARE(testing::readFile(path), QByteArray("(A) one\n"));
    }

    void saveLeavesNoTemporaryFiles()
    {
        // spec: file-sync/Atomic saving
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QCOMPARE(file.edit({0, "one"}, prioritize), SaveResult::Saved);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden), QStringList{QStringLiteral("todo.txt")});
    }

    void failedSaveKeepsOriginal()
    {
        // spec: file-sync/Atomic saving
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        const QByteArray original = "one\n" + QByteArray(200, 'x') + "\n";
        testing::writeFile(path, original);
        TodoFile file(path);

        struct rlimit saved;
        QCOMPARE(getrlimit(RLIMIT_FSIZE, &saved), 0);
        std::signal(SIGXFSZ, SIG_IGN);
        struct rlimit limited = saved;
        limited.rlim_cur = 64;
        QCOMPARE(setrlimit(RLIMIT_FSIZE, &limited), 0);
        const auto result = file.edit({0, "one"}, prioritize);
        QCOMPARE(setrlimit(RLIMIT_FSIZE, &saved), 0);

        QCOMPARE(result, SaveResult::IoError);
        QVERIFY(!file.lastError().isEmpty());
        QCOMPARE(testing::readFile(path), original);
        QCOMPARE(QDir(dir.path()).entryList(QDir::Files | QDir::Hidden), QStringList{QStringLiteral("todo.txt")});
    }

    void symlinkStaysALink()
    {
        // spec: file-sync/Symlinks and permissions are preserved
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("real")));
        const QString target = dir.filePath(QStringLiteral("real/todo.txt"));
        const QString link = dir.filePath(QStringLiteral("link.txt"));
        testing::writeFile(target, "one\n");
        QVERIFY(QFile::link(target, link));
        TodoFile file(link);
        QCOMPARE(file.edit({0, "one"}, prioritize), SaveResult::Saved);
        QVERIFY(QFileInfo(link).isSymLink());
        QCOMPARE(QFileInfo(link).symLinkTarget(), target);
        QCOMPARE(testing::readFile(target), QByteArray("(A) one\n"));
    }

    void permissionsArePreserved()
    {
        // spec: file-sync/Symlinks and permissions are preserved
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        const QFileDevice::Permissions mode = QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadUser | QFileDevice::WriteUser | QFileDevice::ReadGroup;
        QVERIFY(QFile::setPermissions(path, mode));
        TodoFile file(path);
        QCOMPARE(file.edit({0, "one"}, prioritize), SaveResult::Saved);
        QCOMPARE(QFile::permissions(path), mode);
    }

    void externalChangeBeforeEditIsKept()
    {
        // spec: file-sync/Edits apply to the latest content
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\ntwo\n");
        TodoFile file(path);
        testing::appendToFile(path, "three\n");
        QCOMPARE(file.edit({1, "two"}, prioritize), SaveResult::Saved);
        QCOMPARE(testing::readFile(path), QByteArray("one\n(A) two\nthree\n"));
    }

    void externalChangeDuringSaveIsRetried()
    {
        // spec: file-sync/Edits apply to the latest content
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        int calls = 0;
        const auto result = file.transact(std::function<bool(TodoDocument &)>([&](TodoDocument &document) {
            if (++calls == 1) {
                testing::appendToFile(path, "sneaky\n");
            }
            return setPriority(document.line(0), 'A') == EditResult::Applied;
        }));
        QCOMPARE(result, SaveResult::Saved);
        QCOMPARE(calls, 2);
        QCOMPARE(testing::readFile(path), QByteArray("(A) one\nsneaky\n"));
    }

    void persistentExternalChangeIsAConflict()
    {
        // spec: file-sync/Edits apply to the latest content
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        int calls = 0;
        const auto result = file.transact(std::function<bool(TodoDocument &)>([&](TodoDocument &document) {
            testing::appendToFile(path, "again\n");
            ++calls;
            return setPriority(document.line(0), 'A') == EditResult::Applied;
        }));
        QCOMPARE(result, SaveResult::Conflict);
        QCOMPARE(calls, 3);
        QCOMPARE(testing::readFile(path), QByteArray("one\nagain\nagain\nagain\n"));
    }

    void uneditedLinesStayIdentical()
    {
        // spec: file-sync/Edits apply to the latest content
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "first  line\r\nsecond\r\n\r\nlast\xFF");
        TodoFile file(path);
        QCOMPARE(file.edit({1, "second"}, prioritize), SaveResult::Saved);
        QCOMPARE(testing::readFile(path), QByteArray("first  line\r\n(A) second\r\n\r\nlast\xFF"));
    }

    void movedLineIsEditedAtItsNewPosition()
    {
        // spec: file-sync/Line relocation and conflicts
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "target\nother\n");
        TodoFile file(path);
        testing::writeFile(path, "inserted\ntarget\nother\n");
        QCOMPARE(file.edit({0, "target"}, prioritize), SaveResult::Saved);
        QCOMPARE(testing::readFile(path), QByteArray("inserted\n(A) target\nother\n"));
    }

    void goneLineIsAConflict()
    {
        // spec: file-sync/Line relocation and conflicts
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "target\nother\n");
        TodoFile file(path);
        testing::writeFile(path, "changed\nother\n");
        QCOMPARE(file.edit({0, "target"}, prioritize), SaveResult::Conflict);
        QCOMPARE(testing::readFile(path), QByteArray("changed\nother\n"));
    }

    void ambiguousLineIsAConflict()
    {
        // spec: file-sync/Line relocation and conflicts
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "x\ndup\ndup\n");
        TodoFile file(path);
        QCOMPARE(file.edit({0, "dup"}, prioritize), SaveResult::Conflict);
        QCOMPARE(testing::readFile(path), QByteArray("x\ndup\ndup\n"));
    }

    void recreateWritesLastKnownContent()
    {
        // spec: file-sync/Explicit recreation
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\ntwo\n");
        TodoFile file(path);
        QVERIFY(QFile::remove(path));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QSignalSpy reappeared(&file, &TodoFile::reappeared);
        QCOMPARE(file.recreate(), SaveResult::Saved);
        QCOMPARE(file.state(), FileState::Ready);
        QCOMPARE(testing::readFile(path), QByteArray("one\ntwo\n"));
        QTest::qWait(400);
        QCOMPARE(reappeared.count(), 0);
        QCOMPARE(file.edit({0, "one"}, prioritize), SaveResult::Saved);
    }

    void recreateWithoutDirectoryFails()
    {
        // spec: file-sync/Explicit recreation
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("a")));
        const QString path = dir.filePath(QStringLiteral("a/todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QVERIFY(QDir(dir.filePath(QStringLiteral("a"))).removeRecursively());
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QCOMPARE(file.recreate(), SaveResult::IoError);
        QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("a"))));
        QCOMPARE(file.state(), FileState::Missing);
    }

    void concurrentWriterNeverCorruptsTheFile()
    {
        // spec: file-sync/Edits apply to the latest content
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "task\n");
        TodoFile file(path);

        std::thread writer([path] {
            for (int i = 0; i < 100; ++i) {
                QFile out(path);
                if (out.open(QIODevice::WriteOnly | QIODevice::Append)) {
                    out.write("ext " + QByteArray::number(i) + "\n");
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
        });
        for (int i = 0; i < 100; ++i) {
            const QByteArray first = file.document().line(0).content();
            const auto result = file.edit({0, first}, [i](TodoLine &line) {
                return setPriority(line, char('A' + i % 26));
            });
            QVERIFY(result == SaveResult::Saved || result == SaveResult::Conflict || result == SaveResult::Unchanged);
            QTest::qWait(1);
        }
        writer.join();

        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), testing::readFile(path), signalTimeoutMs);
        const QByteArray disk = testing::readFile(path);
        QVERIFY(disk.endsWith('\n'));
        const QRegularExpression valid(QStringLiteral("^((\\([A-Z]\\) )?task|ext \\d+)$"));
        for (const QByteArray &line : disk.split('\n').mid(0, disk.count('\n'))) {
            QVERIFY2(valid.match(QString::fromUtf8(line)).hasMatch(), line.constData());
        }
    }

    void readOnlyDirectoryIsNotWritable()
    {
        // spec: file-sync/Read-only files
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("ro")));
        const QString path = dir.filePath(QStringLiteral("ro/todo.txt"));
        testing::writeFile(path, "one\n");
        QVERIFY(QFile::setPermissions(dir.filePath(QStringLiteral("ro")), QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        TodoFile file(path);
        const bool writable = file.isWritable();
        const auto result = file.edit({0, "one"}, prioritize);
        QVERIFY(QFile::setPermissions(dir.filePath(QStringLiteral("ro")), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QVERIFY(!writable);
        QCOMPARE(result, SaveResult::ReadOnly);
        QCOMPARE(testing::readFile(path), QByteArray("one\n"));
    }
};

QTEST_MAIN(TstFileSave)
#include "tst_file_save.moc"
