#include "lineedits.h"
#include "tododocument.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>

using namespace wombat;

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    const QByteArray input(reinterpret_cast<const char *>(data), qsizetype(size));
    auto document = TodoDocument::fromBytes(input);
    if (document.toBytes() != input) {
        std::abort();
    }
    if (document.lineCount() == 0) {
        return 0;
    }

    const qsizetype target = data[0] % document.lineCount();
    QList<QByteArray> before;
    for (const TodoLine &line : document.lines()) {
        before.append(line.raw());
    }
    TodoLine &line = document.line(target);
    switch (size > 1 ? data[1] % 6 : 0) {
    case 0:
        setPriority(line, 'A');
        break;
    case 1:
        complete(line, QDate(2024, 5, 2));
        break;
    case 2:
        uncomplete(line);
        break;
    case 3:
        setTag(line, QStringLiteral("due"), QStringLiteral("2024-07-01"));
        break;
    case 4:
        removeTag(line, QStringLiteral("due"));
        break;
    default:
        setDescription(line, QStringLiteral("text"));
        break;
    }
    for (qsizetype i = 0; i < document.lineCount(); ++i) {
        if (i != target && document.line(i).raw() != before.at(i)) {
            std::abort();
        }
    }
    return 0;
}
