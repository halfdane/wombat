#include "testing.h"

using namespace wombat;

class TstFileWatch : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QVERIFY(m_home.isValid());
        qputenv("XDG_DATA_HOME", m_home.filePath(QStringLiteral("share")).toUtf8());
        QVERIFY(QDir(m_home.path()).mkpath(QStringLiteral("share/Trash/files")));
        QVERIFY(QDir(m_home.path()).mkpath(QStringLiteral("share/Trash/info")));
    }

    void externalAppend()
    {
        // spec: file-sync/External changes are picked up
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QSignalSpy spy(&file, &TodoFile::changed);
        testing::appendToFile(path, "two\n");
        QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 1, signalTimeoutMs);
        QCOMPARE(spy.first().first().value<ChangeOrigin>(), ChangeOrigin::External);
        QCOMPARE(testing::contentOf(file), QByteArray("one\ntwo\n"));
    }

    void rewriteWithSameBytesReportsNothing()
    {
        // spec: file-sync/External changes are picked up
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QSignalSpy spy(&file, &TodoFile::changed);
        testing::writeFile(path, "one\n");
        QTest::qWait(600);
        QCOMPARE(spy.count(), 0);
    }

    void atomicReplacementIsFollowed()
    {
        // spec: file-sync/Atomic replacement by other programs
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        testing::replaceByRename(path, "replaced\n");
        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), QByteArray("replaced\n"), signalTimeoutMs);
        testing::replaceByRename(path, "replaced again\n");
        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), QByteArray("replaced again\n"), signalTimeoutMs);
        testing::appendToFile(path, "tail\n");
        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), QByteArray("replaced again\ntail\n"), signalTimeoutMs);
    }

    void burstsAreCoalesced()
    {
        // spec: file-sync/Bursts are coalesced
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "start\n");
        TodoFile file(path);
        QSignalSpy spy(&file, &TodoFile::changed);
        QByteArray expected = "start\n";
        for (int i = 0; i < 20; ++i) {
            expected += "line " + QByteArray::number(i) + "\n";
            testing::writeFile(path, expected);
        }
        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), expected, signalTimeoutMs);
        QTest::qWait(400);
        QVERIFY2(spy.count() <= 5, qPrintable(QString::number(spy.count())));
        QCOMPARE(testing::contentOf(file), expected);
    }

    void deletedFileIsMissing()
    {
        // spec: file-sync/Missing file
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\ntwo\n");
        TodoFile file(path);
        QSignalSpy spy(&file, &TodoFile::stateChanged);
        QVERIFY(QFile::remove(path));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(testing::contentOf(file), QByteArray("one\ntwo\n"));
        QVERIFY(!file.isWritable());
    }

    void movedFileIsMissingAndNotFollowed()
    {
        // spec: file-sync/Missing file
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        const QString moved = dir.filePath(QStringLiteral("moved.txt"));
        QVERIFY(QFile::rename(path, moved));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        testing::appendToFile(moved, "more\n");
        QTest::qWait(400);
        QCOMPARE(testing::contentOf(file), QByteArray("one\n"));
        QCOMPARE(file.state(), FileState::Missing);
    }

    void trashedFileIsMissing()
    {
        // spec: file-sync/Missing file
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QVERIFY(QFile::moveToTrash(path));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
    }

    void removedDirectoryIsMissing()
    {
        // spec: file-sync/Missing file
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("a/b")));
        const QString path = dir.filePath(QStringLiteral("a/b/todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QVERIFY(QDir(dir.filePath(QStringLiteral("a"))).removeRecursively());
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QCOMPARE(testing::contentOf(file), QByteArray("one\n"));
    }

    void editWhileMissingCreatesNothing()
    {
        // spec: file-sync/Missing file
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QVERIFY(QFile::remove(path));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        const auto result = file.edit({0, "one"}, [](TodoLine &line) {
            return setPriority(line, 'A');
        });
        QCOMPARE(result, SaveResult::Missing);
        QVERIFY(!QFile::exists(path));
    }

    void restoredFromTrashReappears()
    {
        // spec: file-sync/Reappearing file is loaded
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QString trashed;
        QVERIFY(QFile::moveToTrash(path, &trashed));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QSignalSpy spy(&file, &TodoFile::reappeared);
        QVERIFY(QFile::rename(trashed, path));
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, signalTimeoutMs);
        QCOMPARE(file.state(), FileState::Ready);
        QCOMPARE(testing::contentOf(file), QByteArray("one\n"));
        QVERIFY(file.isWritable());
    }

    void recreatedDirectoryReappears()
    {
        // spec: file-sync/Reappearing file is loaded
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("a")));
        const QString path = dir.filePath(QStringLiteral("a/todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QVERIFY(QDir(dir.filePath(QStringLiteral("a"))).removeRecursively());
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("a")));
        testing::writeFile(path, "fresh\n");
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Ready, signalTimeoutMs);
        QCOMPARE(testing::contentOf(file), QByteArray("fresh\n"));
    }

    void differentFileWithSameNameIsLoaded()
    {
        // spec: file-sync/Reappearing file is loaded
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        TodoFile file(path);
        QVERIFY(QFile::remove(path));
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Missing, signalTimeoutMs);
        QSignalSpy spy(&file, &TodoFile::reappeared);
        testing::writeFile(path, "something else\n");
        QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, signalTimeoutMs);
        QCOMPARE(testing::contentOf(file), QByteArray("something else\n"));
    }

    void missingAtStartIsLoadedWhenCreated()
    {
        // spec: file-sync/Initial load
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        TodoFile file(path);
        QCOMPARE(file.state(), FileState::Missing);
        testing::writeFile(path, "born\n");
        QTRY_COMPARE_WITH_TIMEOUT(file.state(), FileState::Ready, signalTimeoutMs);
        QCOMPARE(testing::contentOf(file), QByteArray("born\n"));
    }

    void changeThroughSymlinkTargetIsReported()
    {
        // spec: file-sync/Symlinks and permissions are preserved
        QTemporaryDir dir;
        QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("real")));
        const QString target = dir.filePath(QStringLiteral("real/todo.txt"));
        const QString link = dir.filePath(QStringLiteral("link.txt"));
        testing::writeFile(target, "one\n");
        QVERIFY(QFile::link(target, link));
        TodoFile file(link);
        testing::appendToFile(target, "two\n");
        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), QByteArray("one\ntwo\n"), signalTimeoutMs);
        testing::replaceByRename(target, "three\n");
        QTRY_COMPARE_WITH_TIMEOUT(testing::contentOf(file), QByteArray("three\n"), signalTimeoutMs);
    }

private:
    QTemporaryDir m_home;
};

QTEST_MAIN(TstFileWatch)
#include "tst_file_watch.moc"
