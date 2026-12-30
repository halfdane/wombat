#include "tododocument.h"

#include <QtTest>

using namespace wombat;

class TstDocument : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emptyInput()
    {
        const auto document = TodoDocument::fromBytes({});
        QCOMPARE(document.lineCount(), 0);
        QCOMPARE(document.toBytes(), QByteArray());
    }

    void mixedLineEndings()
    {
        // spec: todotxt-format/Exact round-trip
        const QByteArray input = "one\ntwo\r\nthree\n\r\nfour\r";
        const auto document = TodoDocument::fromBytes(input);
        QCOMPARE(document.toBytes(), input);
        QCOMPARE(document.line(0).terminator(), LineTerminator::Lf);
        QCOMPARE(document.line(1).terminator(), LineTerminator::CrLf);
        QCOMPARE(document.line(4).terminator(), LineTerminator::None);
    }

    void noFinalNewline()
    {
        // spec: todotxt-format/Exact round-trip
        const QByteArray input = "one\ntwo";
        const auto document = TodoDocument::fromBytes(input);
        QCOMPARE(document.lineCount(), 2);
        QCOMPARE(document.line(1).terminator(), LineTerminator::None);
        QCOMPARE(document.toBytes(), input);
    }

    void finalNewlineDoesNotAddLine()
    {
        const auto document = TodoDocument::fromBytes("one\n");
        QCOMPARE(document.lineCount(), 1);
    }

    void byteOrderMark()
    {
        // spec: todotxt-format/Exact round-trip
        const QByteArray input = "\xEF\xBB\xBF(A) first\nsecond\n";
        const auto document = TodoDocument::fromBytes(input);
        QCOMPARE(document.line(0).priority(), std::optional<char>('A'));
        QCOMPARE(document.toBytes(), input);
        QCOMPARE(TodoDocument::fromBytes("\xEF\xBB\xBF").toBytes(), QByteArray("\xEF\xBB\xBF"));
    }

    void invalidUtf8RoundTrip()
    {
        // spec: todotxt-format/Exact round-trip
        const QByteArray input = "caf\xE9 \xFF\xFE +home\n\xC3\x28 ok\n";
        QCOMPARE(TodoDocument::fromBytes(input).toBytes(), input);
    }

    void blankAndTrailingSpacesRoundTrip()
    {
        // spec: todotxt-format/Exact round-trip
        const QByteArray input = "task  \n\n \t \nother\t\n";
        QCOMPARE(TodoDocument::fromBytes(input).toBytes(), input);
    }

    void blankLinesAreKeptButNotTasks()
    {
        // spec: todotxt-format/Blank lines are not tasks
        const auto document = TodoDocument::fromBytes("first\n\n \t\nsecond\n");
        QCOMPARE(document.lineCount(), 4);
        QCOMPARE(document.taskCount(), 2);
        QVERIFY(document.line(1).isBlank());
        QVERIFY(document.line(2).isBlank());
        QCOMPARE(document.line(3).description(), QStringLiteral("second"));
    }

    void garbageLineIsATask()
    {
        // spec: todotxt-format/Every input is accepted
        const auto document = TodoDocument::fromBytes("???:::+@@ (((\n");
        QCOMPARE(document.taskCount(), 1);
        QCOMPARE(document.line(0).description(), QStringLiteral("???:::+@@ ((("));
    }

    void invalidUtf8IsParsed()
    {
        // spec: todotxt-format/Every input is accepted
        const auto document = TodoDocument::fromBytes("(A) caf\xE9 +home\n");
        QCOMPARE(document.taskCount(), 1);
        QCOMPARE(document.line(0).priority(), std::optional<char>('A'));
        QCOMPARE(document.line(0).projects(), QStringList{QStringLiteral("home")});
        QCOMPARE(document.toBytes(), QByteArray("(A) caf\xE9 +home\n"));
    }
};

QTEST_APPLESS_MAIN(TstDocument)
#include "tst_document.moc"
