#include "todoline.h"

#include <QtTest>

using namespace wombat;

namespace
{

TodoLine lineOf(const char *text)
{
    return TodoLine(QByteArray(text), LineTerminator::Lf);
}

QStringList list(std::initializer_list<const char *> values)
{
    QStringList result;
    for (const char *value : values) {
        result.append(QString::fromUtf8(value));
    }
    return result;
}

}

class TstParse : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void completedTask()
    {
        // spec: todotxt-format/Completion marker
        const auto line = lineOf("x 2024-05-02 2024-05-01 Write report");
        QVERIFY(line.isCompleted());
    }

    void markerNeedsLowercaseXAndSpace()
    {
        // spec: todotxt-format/Completion marker
        QVERIFY(!lineOf("xylophone lesson").isCompleted());
        QVERIFY(!lineOf("X done").isCompleted());
        QVERIFY(!lineOf("x").isCompleted());
    }

    void priorityAtStart()
    {
        // spec: todotxt-format/Priority
        const auto line = lineOf("(B) Call mom");
        QCOMPARE(line.priority(), std::optional<char>('B'));
        QCOMPARE(line.description(), QStringLiteral("Call mom"));
    }

    void priorityElsewhereIsIgnored()
    {
        // spec: todotxt-format/Priority
        QVERIFY(!lineOf("Call mom (B)").priority());
        QVERIFY(!lineOf("x (B) Call mom").priority());
        QVERIFY(!lineOf("(b) Call mom").priority());
        QVERIFY(!lineOf("(B)Call mom").priority());
        QVERIFY(!lineOf("(B)").priority());
    }

    void creationDateOnIncompleteTask()
    {
        // spec: todotxt-format/Creation and completion dates
        const auto line = lineOf("(A) 2024-05-01 Write report");
        QCOMPARE(line.creationDate(), std::optional<QDate>(QDate(2024, 5, 1)));
        QVERIFY(!line.completionDate());
        QCOMPARE(line.description(), QStringLiteral("Write report"));
    }

    void completedWithBothDates()
    {
        // spec: todotxt-format/Creation and completion dates
        const auto line = lineOf("x 2024-05-02 2024-05-01 Write report");
        QCOMPARE(line.completionDate(), std::optional<QDate>(QDate(2024, 5, 2)));
        QCOMPARE(line.creationDate(), std::optional<QDate>(QDate(2024, 5, 1)));
        QCOMPARE(line.description(), QStringLiteral("Write report"));
    }

    void completedWithOneDate()
    {
        // spec: todotxt-format/Creation and completion dates
        const auto line = lineOf("x 2024-05-02 Write report");
        QCOMPARE(line.completionDate(), std::optional<QDate>(QDate(2024, 5, 2)));
        QVERIFY(!line.creationDate());
    }

    void impossibleDateIsDescription()
    {
        // spec: todotxt-format/Creation and completion dates
        const auto line = lineOf("2024-02-31 Write report");
        QVERIFY(!line.creationDate());
        QCOMPARE(line.description(), QStringLiteral("2024-02-31 Write report"));
        QVERIFY(!lineOf("2024-5-1 Write report").creationDate());
        QVERIFY(!lineOf("2024-05-01Write report").creationDate());
    }

    void projectsAndContexts()
    {
        // spec: todotxt-format/Projects and contexts
        const auto line = lineOf("Fix door +home +garage @tools");
        QCOMPARE(line.projects(), list({"home", "garage"}));
        QCOMPARE(line.contexts(), list({"tools"}));
    }

    void signInsideWordIsIgnored()
    {
        // spec: todotxt-format/Projects and contexts
        const auto line = lineOf("mail a+b@example.com and + 5 @");
        QVERIFY(line.projects().isEmpty());
        QVERIFY(line.contexts().isEmpty());
    }

    void tagsKeepOrder()
    {
        // spec: todotxt-format/Key-value tags
        const auto line = lineOf("Pay rent due:2024-06-01 rec:1m");
        const QList<Tag> expected{{QStringLiteral("due"), QStringLiteral("2024-06-01")}, {QStringLiteral("rec"), QStringLiteral("1m")}};
        QCOMPARE(line.tags(), expected);
    }

    void urlIsNotATag()
    {
        // spec: todotxt-format/Key-value tags
        QVERIFY(lineOf("Read https://example.com/a").tags().isEmpty());
        QVERIFY(lineOf("empty: value:").tags().isEmpty());
        QVERIFY(lineOf(":value k.y:value").tags().isEmpty());
    }

    void unknownTagIsExposed()
    {
        // spec: todotxt-format/Key-value tags
        const QList<Tag> expected{{QStringLiteral("foo"), QStringLiteral("bar")}, {QStringLiteral("foo"), QStringLiteral("baz")}};
        QCOMPARE(lineOf("do it foo:bar foo:baz").tags(), expected);
    }

    void validDueAndThresholdDates()
    {
        // spec: todotxt-format/Well-known date tags
        const auto line = lineOf("Pay rent due:2024-06-01 t:2024-05-25");
        QCOMPARE(line.dueDate(), std::optional<QDate>(QDate(2024, 6, 1)));
        QCOMPARE(line.thresholdDate(), std::optional<QDate>(QDate(2024, 5, 25)));
    }

    void invalidDueDateKeepsTag()
    {
        // spec: todotxt-format/Well-known date tags
        const auto line = lineOf("Pay rent due:soon");
        QVERIFY(!line.dueDate());
        QCOMPARE(line.tags().size(), 1);
        QCOMPARE(line.tags().first().value, QStringLiteral("soon"));
    }
};

QTEST_APPLESS_MAIN(TstParse)
#include "tst_parse.moc"
