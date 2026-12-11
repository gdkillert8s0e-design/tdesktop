/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "mod/mod_settings.h"

#include "data/data_msg_id.h"
#include "data/data_peer.h"
#include "data/data_session.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "ui/layers/generic_box.h"
#include "ui/layers/show.h"
#include "ui/painter.h"
#include "ui/rp_widget.h"
#include "ui/text/text.h"
#include "window/window_session_controller.h"

#include "styles/style_basic.h"
#include "styles/style_boxes.h"
#include "styles/style_chat.h"
#include "styles/style_widgets.h"

#include <QtCore/QLocale>
#include <QtGui/QPainter>
#include <QtGui/QResizeEvent>

#include <algorithm>
#include <utility>
#include <vector>

namespace Mod {
namespace details {

struct EditsChatEntry {
	Ui::Text::String text;
	QString time;
	int textWidth = 0;
	int width = 0;
	int height = 0;
	int top = 0;
};

class EditsChat final : public Ui::RpWidget {
public:
	static constexpr auto kPadding = 16;
	static constexpr auto kBubblePadding = 10;
	static constexpr auto kSkip = 8;
	static constexpr auto kChipPadding = 10;
	static constexpr auto kRadius = 12;

	EditsChat(
		QWidget *parent,
		QString author,
		QString date,
		std::vector<std::pair<QDateTime, QString>> versions)
	: Ui::RpWidget(parent)
	, _author(std::move(author))
	, _date(std::move(date)) {
		_entries.reserve(versions.size());
		for (const auto &version : versions) {
			_entries.push_back(EditsChatEntry{
				Ui::Text::String(st::messageTextStyle, version.second),
				version.first.toString(u"HH:mm"_q),
			});
		}
	}

	void prepare(int width) {
		resize(width, resizeGetHeight(width));
	}

protected:
	void resizeEvent(QResizeEvent *e) override {
		Ui::RpWidget::resizeEvent(e);
		resize(width(), resizeGetHeight(width()));
	}

	int resizeGetHeight(int newWidth) override {
		const auto maxText = std::max(
			int(newWidth * 0.78) - kBubblePadding * 2,
			40);
		auto top = kPadding
			+ st::semiboldFont->height
			+ kSkip
			+ dateChipHeight()
			+ kSkip;
		for (auto &entry : _entries) {
			entry.textWidth = std::max(
				std::min(entry.text.maxWidth(), maxText),
				20);
			entry.width = entry.textWidth + kBubblePadding * 2;
			entry.height = entry.text.countHeight(entry.textWidth)
				+ kBubblePadding * 2
				+ st::msgDateFont->height;
			entry.top = top;
			top += entry.height + kSkip;
		}
		return top + kPadding;
	}

	void paintEvent(QPaintEvent *e) override {
		auto p = Ui::Painter(this);
		p.setRenderHint(QPainter::Antialiasing);
		p.fillRect(rect(), st::windowBg->c);

		const auto body = width();
		const auto headerWidth = body - 2 * kPadding;
		p.setFont(st::semiboldFont);
		p.setPen(st::windowFg->c);
		p.drawText(
			QRect(
				kPadding,
				kPadding,
				headerWidth,
				st::semiboldFont->height),
			Qt::AlignLeft | Qt::AlignVCenter,
			st::semiboldFont->elided(_author, headerWidth));

		const auto chipHeight = dateChipHeight();
		const auto chipWidth = st::msgDateFont->width(_date)
			+ kChipPadding * 2;
		const auto chipLeft = (body - chipWidth) / 2;
		const auto chipTop = kPadding + st::semiboldFont->height + kSkip;
		p.setPen(Qt::NoPen);
		p.setBrush(st::windowBgOver->c);
		p.drawRoundedRect(
			QRect(chipLeft, chipTop, chipWidth, chipHeight),
			chipHeight / 2.,
			chipHeight / 2.);
		p.setFont(st::msgDateFont);
		p.setPen(st::windowSubTextFg->c);
		p.drawText(
			QRect(chipLeft, chipTop, chipWidth, chipHeight),
			Qt::AlignCenter,
			_date);

		for (const auto &entry : _entries) {
			const auto left = body - kPadding - entry.width;
			const auto bubble = QRect(
				left,
				entry.top,
				entry.width,
				entry.height);
			p.setPen(Qt::NoPen);
			p.setBrush(st::msgOutBg->c);
			p.drawRoundedRect(bubble, kRadius, kRadius);

			p.setPen(st::historyTextOutFg->c);
			entry.text.draw(
				p,
				left + kBubblePadding,
				entry.top + kBubblePadding,
				entry.textWidth,
				style::al_top);

			p.setFont(st::msgDateFont);
			p.setPen(st::historyTextOutFg->c);
			p.drawText(
				QRect(
					left + kBubblePadding,
					entry.top + entry.height
						- kBubblePadding
						- st::msgDateFont->height,
					entry.width - 2 * kBubblePadding,
					st::msgDateFont->height),
				Qt::AlignRight | Qt::AlignVCenter,
				entry.time);
		}
	}

private:
	static int dateChipHeight() {
		return st::msgDateFont->height + 8;
	}

	QString _author;
	QString _date;
	std::vector<EditsChatEntry> _entries;

};

inline void ShowEditsBox(
		not_null<Window::SessionController*> controller,
		FullMsgId id) {
	const auto edits = EditsFor(id);
	if (!edits || edits->empty()) {
		return;
	}
	auto versions = std::vector<std::pair<QDateTime, QString>>();
	versions.reserve(edits->size() + 1);
	versions.push_back({ edits->front().time, edits->front().oldText });
	for (const auto &record : *edits) {
		if (versions.back().second != record.newText) {
			versions.push_back({ record.time, record.newText });
		}
	}
	const auto author = controller->session().data().peer(id.peer)->name();
	const auto date = QLocale().toString(
		versions.front().first.date(),
		u"d MMMM"_q);

	controller->uiShow()->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setNoContentMargin(true);
		auto chat = object_ptr<EditsChat>(
			box,
			author,
			date,
			versions);
		chat->prepare(st::boxWidth);
		box->addRow(std::move(chat));
		box->addButton(tr::lng_close(), [=] {
			box->closeBox();
		});
	}));
}

} // namespace details

inline void ShowEdits(
		not_null<Window::SessionController*> controller,
		FullMsgId id) {
	details::ShowEditsBox(controller, id);
}

} // namespace Mod
