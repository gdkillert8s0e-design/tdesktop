/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "mod/mod_row_icons.h"

#include "apiwrap.h"
#include "base/flat_map.h"
#include "core/application.h"
#include "data/data_document.h"
#include "data/data_session.h"
#include "data/stickers/data_custom_emoji.h"
#include "main/main_session.h"
#include "window/window_controller.h"
#include "window/window_session_controller.h"

#include "styles/style_menu_icons.h"

#include <crl/crl_time.h>
#include <QtGui/QColor>
#include <QtGui/QPainter>
#include <algorithm>
#include <array>
#include <map>
#include <rpl/event_stream.h>

namespace Mod::RowIcons {
namespace {

QString SetName() {
	return QString::fromLatin1("StaticGramRed_by_StaticGramApp");
}

QString Normalize(QString value) {
	return value.remove(QChar(0xFE0F)).trimmed();
}

class Pack final {
public:
	static Pack &Instance() {
		static auto result = Pack();
		return result;
	}

	void ensure(not_null<Main::Session*> session) {
		if (_session == session || _requestId) {
			return;
		}
		_session = session;
		_requestId = session->api().request(MTPmessages_GetStickerSet(
			MTP_inputStickerSetShortName(MTP_string(SetName())),
			MTP_int(0)
		)).done([=](const MTPmessages_StickerSet &set) {
			_requestId = 0;
			set.match([&](const MTPDmessages_stickerSet &data) {
				for (const auto &doc : data.vdocuments().v) {
					const auto document = _session->data().processDocument(
						doc);
					if (const auto sticker = document->sticker()) {
						const auto alt = Normalize(sticker->alt);
						if (!alt.isEmpty()
							&& _docs.find(alt) == _docs.end()) {
							_docs.emplace(alt, document);
						}
					}
				}
				_updated.fire({});
			}, [](const auto &) {
			});
		}).fail([=] {
			_requestId = 0;
		}).send();
	}

	[[nodiscard]] rpl::producer<> updated() const {
		return _updated.events();
	}

	[[nodiscard]] std::unique_ptr<Ui::Text::CustomEmoji> makeAlt(
			const QString &alt,
			Fn<void()> repaint,
			int size) {
		const auto i = _docs.find(Normalize(alt));
		if (!_session || i == _docs.end()) {
			return nullptr;
		}
		return _session->data().customEmojiManager().create(
			i->second,
			std::move(repaint),
			Data::CustomEmojiSizeTag::Isolated,
			size);
	}

private:
	Main::Session *_session = nullptr;
	mtpRequestId _requestId = 0;
	base::flat_map<QString, not_null<DocumentData*>> _docs;
	rpl::event_stream<> _updated;

};

const std::map<const style::icon*, QString> &EmojiByIcon() {
	static const auto result = [] {
		auto map = std::map<const style::icon*, QString>();
		map.emplace(&st::menuIconProfile, QString::fromUtf8("\xF0\x9F\x91\xA4"));
		map.emplace(&st::menuIconPhone, QString::fromUtf8("\xF0\x9F\x93\x9E"));
		map.emplace(&st::menuIconUsername, QString::fromUtf8("\xF0\x9F\x91\xA4"));
		map.emplace(&st::menuIconNotifications, QString::fromUtf8("\xF0\x9F\x94\x94"));
		map.emplace(&st::menuIconLock, QString::fromUtf8("\xF0\x9F\x94\x91"));
		map.emplace(&st::menuIconChatBubble, QString::fromUtf8("\xF0\x9F\x92\xAC"));
		map.emplace(&st::menuIconShowInFolder, QString::fromUtf8("\xF0\x9F\x93\x81"));
		map.emplace(&st::menuIconManage, QString::fromUtf8("\xE2\x9A\x99\xEF\xB8\x8F"));
		map.emplace(&st::menuIconUnmute, QString::fromUtf8("\xF0\x9F\x8E\xB5"));
		map.emplace(&st::menuIconPalette, QString::fromUtf8("\xF0\x9F\x96\xBC"));
		map.emplace(&st::menuIconPowerUsage, QString::fromUtf8("\xF0\x9F\x92\xA4"));
		map.emplace(&st::menuIconTranslate, QString::fromUtf8("\xF0\x9F\x97\xA3"));
		map.emplace(&st::menuIconTon, QString::fromUtf8("\xF0\x9F\x92\xB0"));
		map.emplace(&st::menuIconShop, QString::fromUtf8("\xF0\x9F\x93\x88"));
		map.emplace(&st::menuIconGiftPremium, QString::fromUtf8("\xF0\x9F\x8E\x81"));
		map.emplace(&st::menuIconFaq, QString::fromUtf8("\xE2\x9D\x94"));
		map.emplace(&st::menuIconEmojiObjects, QString::fromUtf8("\xE2\x84\xB9\xEF\xB8\x8F"));
		map.emplace(&st::menuIconShowInChat, QString::fromUtf8("\xF0\x9F\x91\x81"));
		map.emplace(&st::menuIconDiscussion, QString::fromUtf8("\xF0\x9F\x92\xAC"));
		map.emplace(&st::menuIconCopy, QString::fromUtf8("\xF0\x9F\x93\x8B"));
		map.emplace(&st::menuIconStickers, QString::fromUtf8("\xF0\x9F\x99\x82"));
		map.emplace(&st::menuIconPermissions, QString::fromUtf8("\xF0\x9F\x9B\xA1"));
		map.emplace(&st::menuIconDeleteAttention, QString::fromUtf8("\xF0\x9F\x97\x91"));
		map.emplace(&st::menuIconChannel, QString::fromUtf8("\xF0\x9F\x93\xA2"));
		map.emplace(&st::menuIconNetwork, QString::fromUtf8("\xF0\x9F\x94\x97"));
		map.emplace(&st::menuIconGroups, QString::fromUtf8("\xF0\x9F\x91\xA5"));
		map.emplace(&st::menuIconGroupReactions, QString::fromUtf8("\xF0\x9F\x92\x9F"));
		map.emplace(&st::menuIconEmoji, QString::fromUtf8("\xF0\x9F\x98\x9C"));
		map.emplace(&st::menuIconEdit, QString::fromUtf8("\xE2\x9C\x8F\xEF\xB8\x8F"));
		map.emplace(&st::menuIconChangeColors, QString::fromUtf8("\xF0\x9F\x8E\x88"));
		map.emplace(&st::menuIconTTL, QString::fromUtf8("\xE2\x8F\xB3"));
		map.emplace(&st::menuIconShortcut, QString::fromUtf8("\xE2\x96\xB6\xEF\xB8\x8F"));
		map.emplace(&st::menuIconShare, QString::fromUtf8("\xF0\x9F\x93\xA4"));
		map.emplace(&st::menuIconReplace, QString::fromUtf8("\xE2\x86\xA9\xEF\xB8\x8F"));
		map.emplace(&st::menuIconRecoveryEmail, QString::fromUtf8("\xF0\x9F\x93\x91"));
		map.emplace(&st::menuIconPremium, QString::fromUtf8("\xE2\xAD\x90\xEF\xB8\x8F"));
		map.emplace(&st::menuIconPin, QString::fromUtf8("\xF0\x9F\x93\x8C"));
		map.emplace(&st::menuIconNightMode, QString::fromUtf8("\xF0\x9F\x92\xA4"));
		map.emplace(&st::menuIconLink, QString::fromUtf8("\xF0\x9F\x94\x97"));
		map.emplace(&st::menuIconLeaveAttention, QString::fromUtf8("\xE2\x9B\x94\xEF\xB8\x8F"));
		map.emplace(&st::menuIconIpAddress, QString::fromUtf8("\xF0\x9F\x93\x8D"));
		map.emplace(&st::menuIconFont, QString::fromUtf8("\xE2\x9C\x8F\xEF\xB8\x8F"));
		map.emplace(&st::menuIconDevices, QString::fromUtf8("\xF0\x9F\xA4\xB3"));
		map.emplace(&st::menuIconDelete, QString::fromUtf8("\xF0\x9F\x97\x91"));
		map.emplace(&st::menuIconBlock, QString::fromUtf8("\xF0\x9F\x9A\xAB"));
		map.emplace(&st::menuIconWinHello, QString::fromUtf8("\xF0\x9F\x94\x91"));
		map.emplace(&st::menuIconUnpin, QString::fromUtf8("\xF0\x9F\x93\x8C"));
		map.emplace(&st::menuIconTouchID, QString::fromUtf8("\xF0\x9F\x94\x91"));
		map.emplace(&st::menuIconTopics, QString::fromUtf8("\xF0\x9F\x93\x91"));
		map.emplace(&st::menuIconTimer, QString::fromUtf8("\xE2\x8F\xB3"));
		map.emplace(&st::menuIconTagSell, QString::fromUtf8("\xF0\x9F\x92\xB0"));
		map.emplace(&st::menuIconTagRemove, QString::fromUtf8("\xE2\x9D\x8C"));
		map.emplace(&st::menuIconSystemPwd, QString::fromUtf8("\xF0\x9F\x94\x93"));
		map.emplace(&st::menuIconStorage, QString::fromUtf8("\xF0\x9F\x93\x81"));
		map.emplace(&st::menuIconStealth, QString::fromUtf8("\xF0\x9F\xAB\xA3"));
		map.emplace(&st::menuIconStats, QString::fromUtf8("\xF0\x9F\x93\x8A"));
		map.emplace(&st::menuIconStartStream, QString::fromUtf8("\xF0\x9F\x8E\x99"));
		map.emplace(&st::menuIconSoundOn, QString::fromUtf8("\xF0\x9F\x8E\xB5"));
		map.emplace(&st::menuIconSettings, QString::fromUtf8("\xE2\x9A\x99\xEF\xB8\x8F"));
		map.emplace(&st::menuIconQrCode, QString::fromUtf8("\xF0\x9F\x93\x90"));
		map.emplace(&st::menuIconPhoto, QString::fromUtf8("\xF0\x9F\x96\xBC"));
		map.emplace(&st::menuIconNftWear, QString::fromUtf8("\xF0\x9F\x91\x91"));
		map.emplace(&st::menuIconNftTakeOff, QString::fromUtf8("\xF0\x9F\x91\x91"));
		map.emplace(&st::menuIconNewWindow, QString::fromUtf8("\xE2\x9E\x95"));
		map.emplace(&st::menuIconMarkUnread, QString::fromUtf8("\xF0\x9F\x94\xB4"));
		map.emplace(&st::menuIconInviteSettings, QString::fromUtf8("\xF0\x9F\x94\x97"));
		map.emplace(&st::menuIconInvite, QString::fromUtf8("\xE2\x9E\x95"));
		map.emplace(&st::menuIconInfo, QString::fromUtf8("\xE2\x84\xB9\xEF\xB8\x8F"));
		map.emplace(&st::menuIconImportTheme, QString::fromUtf8("\xF0\x9F\x96\xBC"));
		map.emplace(&st::menuIconExport, QString::fromUtf8("\xF0\x9F\x93\xA4"));
		map.emplace(&st::menuIconExperimental, QString::fromUtf8("\xF0\x9F\x94\xA7"));
		map.emplace(&st::menuIconEarn, QString::fromUtf8("\xF0\x9F\x92\xB0"));
		map.emplace(&st::menuIconDownload, QString::fromUtf8("\xF0\x9F\x94\xBD"));
		map.emplace(&st::menuIconDockBounce, QString::fromUtf8("\xF0\x9F\x8E\x88"));
		map.emplace(&st::menuIconCreatePoll, QString::fromUtf8("\xF0\x9F\x93\x8A"));
		map.emplace(&st::menuIconCraft, QString::fromUtf8("\xF0\x9F\x94\xA7"));
		map.emplace(&st::menuIconCancel, QString::fromUtf8("\xE2\x9D\x8C"));
		map.emplace(&st::menuIconCallsReceive, QString::fromUtf8("\xF0\x9F\x93\x9E"));
		map.emplace(&st::menuIconBlockSettings, QString::fromUtf8("\xF0\x9F\x9A\xAB"));
		map.emplace(&st::menuIconArchive, QString::fromUtf8("\xF0\x9F\x93\x81"));
		map.emplace(&st::menuIconAppleWatch, QString::fromUtf8("\xF0\x9F\x94\x98"));
		map.emplace(&st::menuIconAddress, QString::fromUtf8("\xF0\x9F\x93\x8D"));
		map.emplace(&st::menuIconAddAccount, QString::fromUtf8("\xE2\x9E\x95"));
		map.emplace(&st::menuIcon2SV, QString::fromUtf8("\xF0\x9F\x94\x91"));
		map.emplace(&st::menuIconMarkRead, QString::fromUtf8("\xE2\x9C\x85"));
		map.emplace(&st::menuIconMute, QString::fromUtf8("\xF0\x9F\x94\x95"));
		map.emplace(&st::menuIconRestore, QString::fromUtf8("\xE2\x86\xA9\xEF\xB8\x8F"));
		return map;
	}();
	return result;
}

Window::SessionController *ActiveController() {
	const auto window = Core::App().activePrimaryWindow();
	return window ? window->sessionController() : nullptr;
}

} // namespace

bool Has(const style::icon *icon) {
	if (!icon) {
		return false;
	}
	static const auto started = crl::now();
	return EmojiByIcon().contains(icon)
		&& (crl::now() - started < 8000);
}

std::unique_ptr<Ui::Text::CustomEmoji> MakeEmoji(
		const style::icon *icon,
		Fn<void()> repaint,
		int size) {
	const auto &map = EmojiByIcon();
	const auto i = icon ? map.find(icon) : map.end();
	const auto controller = ActiveController();
	if (i == map.end() || !controller) {
		return nullptr;
	}
	auto &pack = Pack::Instance();
	pack.ensure(&controller->session());
	return pack.makeAlt(i->second, std::move(repaint), size);
}

rpl::producer<> Updated() {
	return Pack::Instance().updated();
}

void PaintFallback(
		QPainter &p,
		const QRect &rect,
		const style::icon *icon) {
	if (!icon || rect.isEmpty()) {
		return;
	}
	static const auto palette = std::array<QColor, 8>{
		QColor(229, 72, 77),
		QColor(242, 139, 30),
		QColor(214, 170, 30),
		QColor(46, 160, 90),
		QColor(44, 139, 216),
		QColor(122, 90, 216),
		QColor(31, 168, 160),
		QColor(216, 74, 142),
	};
	const auto &map = EmojiByIcon();
	auto index = 0;
	auto found = false;
	for (const auto &entry : map) {
		if (entry.first == icon) {
			found = true;
			break;
		}
		++index;
	}
	if (!found) {
		index = int((reinterpret_cast<quintptr>(icon) >> 5) % palette.size());
	}
	const auto side = std::min(rect.width(), rect.height());
	const auto center = rect.center();
	p.save();
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setPen(Qt::NoPen);
	p.setBrush(palette[index % int(palette.size())]);
	p.drawEllipse(
		QPointF(center.x() + 0.5, center.y() + 0.5),
		side / 2.0 - 0.5,
		side / 2.0 - 0.5);
	p.translate(center.x(), center.y());
	p.scale(0.62, 0.62);
	icon->paint(p, -(side / 2), -(side / 2), side);
	p.restore();
}

} // namespace Mod::RowIcons
