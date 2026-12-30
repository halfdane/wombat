#include "testing.h"

using namespace wombat;

class TstFileLoad : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void existingFile()
    {
        // spec: file-sync/Initial load
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\ntwo\nthree\n");
        const TodoFile file(path);
        QCOMPARE(file.state(), FileState::Ready);
        QCOMPARE(file.document().taskCount(), 3);
        QVERIFY(file.isWritable());
    }

    void pathDoesNotExist()
    {
        // spec: file-sync/Initial load
        QTemporaryDir dir;
        const TodoFile file(dir.filePath(QStringLiteral("none.txt")));
        QCOMPARE(file.state(), FileState::Missing);
        QCOMPARE(file.document().lineCount(), 0);
        QVERIFY(!file.isWritable());
    }

    void directoryIsAnError()
    {
        // spec: file-sync/Initial load
        QTemporaryDir dir;
        const TodoFile file(dir.path());
        QCOMPARE(file.state(), FileState::Error);
        QVERIFY(!file.lastError().isEmpty());
    }

    void unreadableFileIsAnError()
    {
        // spec: file-sync/Initial load
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        QVERIFY(QFile::setPermissions(path, QFileDevice::WriteOwner));
        const TodoFile file(path);
        QCOMPARE(file.state(), FileState::Error);
        QVERIFY(!file.lastError().isEmpty());
    }

    void readOnlyFileRejectsEdits()
    {
        // spec: file-sync/Read-only files
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("todo.txt"));
        testing::writeFile(path, "one\n");
        QVERIFY(QFile::setPermissions(path, QFileDevice::ReadOwner));
        TodoFile file(path);
        QCOMPARE(file.state(), FileState::Ready);
        QVERIFY(!file.isWritable());
        QCOMPARE(file.document().taskCount(), 1);
        const auto result = file.edit({0, "one"}, [](TodoLine &line) {
            return setPriority(line, 'A');
        });
        QCOMPARE(result, SaveResult::ReadOnly);
        QCOMPARE(testing::readFile(path), QByteArray("one\n"));
    }
};

QTEST_MAIN(TstFileLoad)
#include "tst_file_load.moc"
