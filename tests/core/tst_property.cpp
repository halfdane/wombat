#include "lineedits.h"
#include "tododocument.h"

#include <QRandomGenerator>
#include <QtTest>

using namespace wombat;

namespace
{

const QList<QByteArray> pieces = {
    "x ", "(A) ", "(Z) ", "2024-05-01 ", "2024-02-31 ", "+home ", "@work ", "due:2024-06-01 ", "t:2024-05-25 ", "pri:B ",
    "foo:bar ", "https://example.com ", "word ", "caf\xC3\xA9 ", "\xFF\xFE ", " ", "\t", "  ", "x", "(", ")", "+", "@", ":",
};

const QList<QByteArray> terminators = {"\n", "\r\n", "\n", "\r", ""};

QByteArray randomLine(QRandomGenerator &rng)
{
    QByteArray line;
    const int count = rng.bounded(0, 8);
    for (int i = 0; i < count; ++i) {
        line += pieces.at(rng.bounded(pieces.size()));
    }
    return line;
}

QByteArray randomStructuredDocument(QRandomGenerator &rng)
{
    QByteArray document;
    const int lines = rng.bounded(0, 8);
    for (int i = 0; i < lines; ++i) {
        document += randomLine(rng);
        document += terminators.at(rng.bounded(terminators.size()));
    }
    return document;
}

QByteArray randomBytes(QRandomGenerator &rng)
{
    QByteArray bytes;
    const int count = rng.bounded(0, 64);
    for (int i = 0; i < count; ++i) {
        const quint32 pick = rng.bounded(8);
        bytes.append(pick < 3 ? "\n\r x+@:()-0"[rng.bounded(11)] : char(rng.bounded(256)));
    }
    return bytes;
}

EditResult applyRandomEdit(TodoLine &line, QRandomGenerator &rng)
{
    switch (rng.bounded(7)) {
    case 0:
        return setPriority(line, rng.bounded(2) ? std::optional<char>('A' + rng.bounded(27)) : std::nullopt);
    case 1:
        return complete(line, rng.bounded(5) ? QDate(2024, 5, 2) : QDate());
    case 2:
        return uncomplete(line);
    case 3:
        return setTag(line, rng.bounded(2) ? QStringLiteral("due") : QStringLiteral("k y"), QStringLiteral("2024-07-01"));
    case 4:
        return removeTag(line, rng.bounded(2) ? QStringLiteral("due") : QStringLiteral("pri"));
    case 5:
        return setDescription(line, QString::fromUtf8(randomLine(rng)));
    default:
        return setDescription(line, QStringLiteral("a\nb"));
    }
}

}

class TstProperty : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void randomBytesRoundTrip()
    {
        // spec: todotxt-format/Exact round-trip
        QRandomGenerator rng(12345);
        for (int i = 0; i < 5000; ++i) {
            const QByteArray input = randomBytes(rng);
            QCOMPARE(TodoDocument::fromBytes(input).toBytes(), input);
        }
    }

    void randomStructuredDocumentsRoundTrip()
    {
        // spec: todotxt-format/Exact round-trip
        QRandomGenerator rng(67890);
        for (int i = 0; i < 5000; ++i) {
            const QByteArray input = randomStructuredDocument(rng);
            QCOMPARE(TodoDocument::fromBytes(input).toBytes(), input);
        }
    }

    void editsOnlyTouchOneLine()
    {
        // spec: todotxt-format/Edits change only the edited line
        QRandomGenerator rng(24680);
        for (int i = 0; i < 5000; ++i) {
            const QByteArray input = randomStructuredDocument(rng);
            auto document = TodoDocument::fromBytes(input);
            if (document.lineCount() == 0) {
                continue;
            }
            const qsizetype target = rng.bounded(document.lineCount());
            QList<QByteArray> before;
            for (const TodoLine &line : document.lines()) {
                before.append(line.raw());
            }
            const LineTerminator terminator = document.line(target).terminator();

            const EditResult result = applyRandomEdit(document.line(target), rng);

            QCOMPARE(document.lineCount(), before.size());
            QCOMPARE(document.line(target).terminator(), terminator);
            for (qsizetype line = 0; line < document.lineCount(); ++line) {
                if (line != target || result != EditResult::Applied) {
                    QCOMPARE(document.line(line).raw(), before.at(line));
                }
            }
        }
    }
};

QTEST_APPLESS_MAIN(TstProperty)
#include "tst_property.moc"
