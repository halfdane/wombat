#pragma once

#include "todoline.h"

#include <optional>

namespace wombat
{

enum class EditResult {
    Applied,
    NotApplicable,
    Rejected,
};

EditResult setPriority(TodoLine &line, std::optional<char> priority);
EditResult complete(TodoLine &line, const QDate &completionDate);
EditResult uncomplete(TodoLine &line);
EditResult setTag(TodoLine &line, const QString &key, const QString &value);
EditResult removeTag(TodoLine &line, const QString &key);
EditResult setDescription(TodoLine &line, const QString &description);

}
