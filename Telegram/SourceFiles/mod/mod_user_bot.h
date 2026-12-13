/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include <QtCore/QString>

class History;

// StaticGram mod layer: local user-bot commands (.spam and friends).
namespace Mod::UserBot {

[[nodiscard]] bool TryHandle(History *history, const QString &text);

} // namespace Mod::UserBot
