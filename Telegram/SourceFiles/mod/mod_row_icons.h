/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "base/basic_types.h"
#include "ui/style/style_core.h"
#include "ui/text/text_custom_emoji.h"

#include <memory>
#include <QtCore/QRect>
#include <rpl/producer.h>

class QPainter;

namespace Mod::RowIcons {

[[nodiscard]] bool Has(const style::icon *icon);

void PaintFallback(
	QPainter &p,
	const QRect &rect,
	const style::icon *icon);

std::unique_ptr<Ui::Text::CustomEmoji> MakeEmoji(
	const style::icon *icon,
	Fn<void()> repaint,
	int size);

[[nodiscard]] rpl::producer<> Updated();

} // namespace Mod::RowIcons
