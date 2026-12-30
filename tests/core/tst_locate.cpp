#include "tododocument.h"

#include <QtTest>

using namespace wombat;

class TstLocate : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void sameIndexWins()
    {
        // spec: file-sync/Line relocation and conflicts
        const auto document = TodoDocument::fromBytes("a\nb\nb\n");
        QCOMPARE(locateLine(document, {2, "b"}), std::optional<qsizetype>(2));
    }

    void movedLineIsFoundByContent()
    {
        // spec: file-sync/Line relocation and conflicts
        const auto document = TodoDocument::fromBytes("new\na\ntarget\n");
        QCOMPARE(locateLine(document, {1, "target"}), std::optional<qsizetype>(2));
        QCOMPARE(locateLine(document, {99, "target"}), std::optional<qsizetype>(2));
        QCOMPARE(locateLine(document, {-1, "target"}), std::optional<qsizetype>(2));
    }

    void goneLineIsNotFound()
    {
        // spec: file-sync/Line relocation and conflicts
        const auto document = TodoDocument::fromBytes("a\nb\n");
        QVERIFY(!locateLine(document, {0, "target"}));
    }

    void ambiguousLineIsNotFound()
    {
        // spec: file-sync/Line relocation and conflicts
        const auto document = TodoDocument::fromBytes("x\ndup\ndup\n");
        QVERIFY(!locateLine(document, {0, "dup"}));
    }
};

QTEST_APPLESS_MAIN(TstLocate)
#include "tst_locate.moc"
