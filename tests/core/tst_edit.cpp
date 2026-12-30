#include "tododocument.h"

#include <QtTest>

using namespace wombat;

namespace
{

const QDate completionDay(2024, 5, 2);

TodoLine lineOf(const char *text)
{
    return TodoLine(QByteArray(text), LineTerminator::Lf);
}

}

class TstEdit : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void onlyTheEditedLineChanges()
    {
        // spec: todotxt-format/Edits change only the edited line
        const QByteArray input = "first  task\r\nsecond +home\r\nthird\t@x\n";
        auto document = TodoDocument::fromBytes(input);
        QCOMPARE(document.line(1).setPriority('B'), EditResult::Applied);
        QCOMPARE(document.toBytes(), QByteArray("first  task\r\n(B) second +home\r\nthird\t@x\n"));
        QCOMPARE(document.line(1).terminator(), LineTerminator::CrLf);
    }

    void oddSpacingIsKept()
    {
        // spec: todotxt-format/Edits change only the edited line
        auto line = lineOf("Buy   milk  @shop");
        QCOMPARE(line.setTag(QStringLiteral("foo"), QStringLiteral("bar")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Buy   milk  @shop foo:bar"));
    }

    void setPriority()
    {
        // spec: todotxt-format/Set and clear priority
        auto line = lineOf("2024-05-01 Write report");
        QCOMPARE(line.setPriority('C'), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(C) 2024-05-01 Write report"));
        QCOMPARE(line.setPriority('D'), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(D) 2024-05-01 Write report"));
        QCOMPARE(line.creationDate(), std::optional<QDate>(QDate(2024, 5, 1)));
    }

    void clearPriority()
    {
        // spec: todotxt-format/Set and clear priority
        auto line = lineOf("(C) Write report");
        QCOMPARE(line.setPriority(std::nullopt), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Write report"));
    }

    void priorityOnCompletedTaskIsNotApplicable()
    {
        // spec: todotxt-format/Set and clear priority
        auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(line.setPriority('A'), EditResult::NotApplicable);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 Write report"));
        auto incomplete = lineOf("Write report");
        QCOMPARE(incomplete.setPriority('a'), EditResult::Rejected);
        QCOMPARE(incomplete.content(), QByteArray("Write report"));
    }

    void completeWithCreationDate()
    {
        // spec: todotxt-format/Complete a task
        auto line = lineOf("(A) 2024-05-01 Write report");
        QCOMPARE(line.complete(completionDay), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 2024-05-01 Write report pri:A"));
        QVERIFY(line.isCompleted());
        QCOMPARE(line.completionDate(), std::optional<QDate>(completionDay));
        QCOMPARE(line.creationDate(), std::optional<QDate>(QDate(2024, 5, 1)));
    }

    void completeWithoutCreationDate()
    {
        // spec: todotxt-format/Complete a task
        auto line = lineOf("Write report");
        QCOMPARE(line.complete(completionDay), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 Write report"));
        QVERIFY(!line.creationDate());
    }

    void completingTwiceChangesNothing()
    {
        // spec: todotxt-format/Complete a task
        auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(line.complete(QDate(2024, 6, 1)), EditResult::NotApplicable);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 Write report"));
    }

    void uncompleteRestoresPriority()
    {
        // spec: todotxt-format/Uncomplete a task
        auto line = lineOf("x 2024-05-02 2024-05-01 Write report pri:A");
        QCOMPARE(line.uncomplete(), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(A) 2024-05-01 Write report"));
        QCOMPARE(line.priority(), std::optional<char>('A'));
    }

    void uncompleteWithOneDate()
    {
        // spec: todotxt-format/Uncomplete a task
        auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(line.uncomplete(), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Write report"));
        QCOMPARE(line.uncomplete(), EditResult::NotApplicable);
        QCOMPARE(line.content(), QByteArray("Write report"));
    }

    void replaceTagValue()
    {
        // spec: todotxt-format/Set and remove tags
        auto line = lineOf("Pay rent due:2024-06-01");
        QCOMPARE(line.setTag(QStringLiteral("due"), QStringLiteral("2024-07-01")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Pay rent due:2024-07-01"));
    }

    void appendTag()
    {
        // spec: todotxt-format/Set and remove tags
        auto line = lineOf("Pay rent");
        QCOMPARE(line.setTag(QStringLiteral("due"), QStringLiteral("2024-07-01")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Pay rent due:2024-07-01"));
        QCOMPARE(line.setTag(QStringLiteral("bad key"), QStringLiteral("x")), EditResult::Rejected);
        QCOMPARE(line.setTag(QStringLiteral("k"), QStringLiteral("a b")), EditResult::Rejected);
    }

    void removeTag()
    {
        // spec: todotxt-format/Set and remove tags
        auto line = lineOf("Pay rent due:2024-06-01 +home");
        QCOMPARE(line.removeTag(QStringLiteral("due")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Pay rent +home"));
        QCOMPARE(line.removeTag(QStringLiteral("due")), EditResult::NotApplicable);
        auto repeated = lineOf("a due:1 b due:2");
        QCOMPARE(repeated.removeTag(QStringLiteral("due")), EditResult::Applied);
        QCOMPARE(repeated.content(), QByteArray("a b"));
    }

    void replaceDescription()
    {
        // spec: todotxt-format/Replace the description
        auto line = lineOf("(A) 2024-05-01 Write report +work");
        QCOMPARE(line.setDescription(QStringLiteral("Send report")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(A) 2024-05-01 Send report"));
        QCOMPARE(line.terminator(), LineTerminator::Lf);
    }

    void newlineInDescriptionIsRejected()
    {
        // spec: todotxt-format/Replace the description
        auto line = lineOf("Write report");
        QCOMPARE(line.setDescription(QStringLiteral("a\nb")), EditResult::Rejected);
        QCOMPARE(line.setDescription(QStringLiteral("a\rb")), EditResult::Rejected);
        QCOMPARE(line.content(), QByteArray("Write report"));
    }
};

QTEST_APPLESS_MAIN(TstEdit)
#include "tst_edit.moc"
