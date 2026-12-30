#include "lineedits.h"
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
        QCOMPARE(setPriority(document.line(1), 'B'), EditResult::Applied);
        QCOMPARE(document.toBytes(), QByteArray("first  task\r\n(B) second +home\r\nthird\t@x\n"));
        QCOMPARE(document.line(1).terminator(), LineTerminator::CrLf);
    }

    void oddSpacingIsKept()
    {
        // spec: todotxt-format/Edits change only the edited line
        auto line = lineOf("Buy   milk  @shop");
        QCOMPARE(setTag(line, QStringLiteral("foo"), QStringLiteral("bar")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Buy   milk  @shop foo:bar"));
    }

    void setsPriority()
    {
        // spec: todotxt-format/Set and clear priority
        auto line = lineOf("2024-05-01 Write report");
        QCOMPARE(setPriority(line, 'C'), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(C) 2024-05-01 Write report"));
        QCOMPARE(setPriority(line, 'D'), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(D) 2024-05-01 Write report"));
        QCOMPARE(line.creationDate(), std::optional<QDate>(QDate(2024, 5, 1)));
    }

    void clearPriority()
    {
        // spec: todotxt-format/Set and clear priority
        auto line = lineOf("(C) Write report");
        QCOMPARE(setPriority(line, std::nullopt), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Write report"));
    }

    void priorityOnCompletedTaskIsNotApplicable()
    {
        // spec: todotxt-format/Set and clear priority
        auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(setPriority(line, 'A'), EditResult::NotApplicable);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 Write report"));
        auto incomplete = lineOf("Write report");
        QCOMPARE(setPriority(incomplete, 'a'), EditResult::Rejected);
        QCOMPARE(incomplete.content(), QByteArray("Write report"));
    }

    void completeWithCreationDate()
    {
        // spec: todotxt-format/Complete a task
        auto line = lineOf("(A) 2024-05-01 Write report");
        QCOMPARE(complete(line, completionDay), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 2024-05-01 Write report pri:A"));
        QVERIFY(line.isCompleted());
        QCOMPARE(line.completionDate(), std::optional<QDate>(completionDay));
        QCOMPARE(line.creationDate(), std::optional<QDate>(QDate(2024, 5, 1)));
    }

    void completeWithoutCreationDate()
    {
        // spec: todotxt-format/Complete a task
        auto line = lineOf("Write report");
        QCOMPARE(complete(line, completionDay), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 Write report"));
        QVERIFY(!line.creationDate());
    }

    void completingTwiceChangesNothing()
    {
        // spec: todotxt-format/Complete a task
        auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(complete(line, QDate(2024, 6, 1)), EditResult::NotApplicable);
        QCOMPARE(line.content(), QByteArray("x 2024-05-02 Write report"));
    }

    void uncompleteRestoresPriority()
    {
        // spec: todotxt-format/Uncomplete a task
        auto line = lineOf("x 2024-05-02 2024-05-01 Write report pri:A");
        QCOMPARE(uncomplete(line), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(A) 2024-05-01 Write report"));
        QCOMPARE(line.priority(), std::optional<char>('A'));
    }

    void uncompleteWithOneDate()
    {
        // spec: todotxt-format/Uncomplete a task
        auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(uncomplete(line), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Write report"));
        QCOMPARE(uncomplete(line), EditResult::NotApplicable);
        QCOMPARE(line.content(), QByteArray("Write report"));
    }

    void replaceTagValue()
    {
        // spec: todotxt-format/Set and remove tags
        auto line = lineOf("Pay rent due:2024-06-01");
        QCOMPARE(setTag(line, QStringLiteral("due"), QStringLiteral("2024-07-01")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Pay rent due:2024-07-01"));
    }

    void appendTag()
    {
        // spec: todotxt-format/Set and remove tags
        auto line = lineOf("Pay rent");
        QCOMPARE(setTag(line, QStringLiteral("due"), QStringLiteral("2024-07-01")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Pay rent due:2024-07-01"));
        QCOMPARE(setTag(line, QStringLiteral("bad key"), QStringLiteral("x")), EditResult::Rejected);
        QCOMPARE(setTag(line, QStringLiteral("k"), QStringLiteral("a b")), EditResult::Rejected);
    }

    void removesTag()
    {
        // spec: todotxt-format/Set and remove tags
        auto line = lineOf("Pay rent due:2024-06-01 +home");
        QCOMPARE(removeTag(line, QStringLiteral("due")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("Pay rent +home"));
        QCOMPARE(removeTag(line, QStringLiteral("due")), EditResult::NotApplicable);
        auto repeated = lineOf("a due:1 b due:2");
        QCOMPARE(removeTag(repeated, QStringLiteral("due")), EditResult::Applied);
        QCOMPARE(repeated.content(), QByteArray("a b"));
    }

    void replaceDescription()
    {
        // spec: todotxt-format/Replace the description
        auto line = lineOf("(A) 2024-05-01 Write report +work");
        QCOMPARE(setDescription(line, QStringLiteral("Send report")), EditResult::Applied);
        QCOMPARE(line.content(), QByteArray("(A) 2024-05-01 Send report"));
        QCOMPARE(line.terminator(), LineTerminator::Lf);
    }

    void newlineInDescriptionIsRejected()
    {
        // spec: todotxt-format/Replace the description
        auto line = lineOf("Write report");
        QCOMPARE(setDescription(line, QStringLiteral("a\nb")), EditResult::Rejected);
        QCOMPARE(setDescription(line, QStringLiteral("a\rb")), EditResult::Rejected);
        QCOMPARE(line.content(), QByteArray("Write report"));
    }
};

QTEST_APPLESS_MAIN(TstEdit)
#include "tst_edit.moc"
