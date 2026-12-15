/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "data/data_msg_id.h"
#include "settings.h"

#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtGui/QColor>

#include <map>
#include <utility>
#include <vector>

// StaticGram mod layer: ghost mode, anti-delete and anti-edit.
namespace Mod {

struct EditRecord {
	QDateTime time;
	QString oldText;
	QString newText;
};

struct Settings {
	bool ghost = false;
	bool antiDelete = false;
	bool antiEdit = false;
	bool silentSend = false;
	bool hideTyping = false;
	bool userBot = true;
	int selfDestruct = 0;
	QString deleteIconColor = u"#8a8f99"_q;
	QString editIconColor = u"#8a8f99"_q;
	bool hideAds = false;
	bool hideOnline = false;
	bool hideOthersTyping = false;
	bool noEmojiEffects = false;
	bool noGifAutoplay = false;
	bool plainEmoji = false;
	bool disableAnimations = false;
	bool secondsInTime = false;
	bool copyIdMenu = false;
	bool hideOthersOnline = false;
	bool hidePhone = false;
	bool hideLastSeen = false;
	bool copyPostLink = false;
	bool savePhotos = false;
	bool viewOnceAnytime = false;
	bool keepDeletedInChat = false;
	bool showForwardSource = false;
	bool hideForwardCaption = false;
	bool autoCopyText = false;
	bool hideScamBadge = false;
	bool unlimitFolders = false;
	bool showAllReactions = false;
	bool noChatEffects = false;
	bool bigEmojiOff = false;
	bool hdVideoSend = false;
};

inline QString SettingsFilePath() {
	return cWorkingDir() + u"tdata/staticgram.json"_q;
}

inline Settings &Current() {
	static auto settings = [] {
		auto result = Settings();
		auto file = QFile(SettingsFilePath());
		if (file.open(QIODevice::ReadOnly)) {
			const auto json = QJsonDocument::fromJson(file.readAll()).object();
			result.ghost = json.value(u"ghost"_q).toBool();
			result.antiDelete = json.value(u"antiDelete"_q).toBool();
			result.antiEdit = json.value(u"antiEdit"_q).toBool();
			result.silentSend = json.value(u"silentSend"_q).toBool();
			result.hideTyping = json.value(u"hideTyping"_q).toBool();
			if (json.contains(u"userBot"_q)) {
				result.userBot = json.value(u"userBot"_q).toBool();
			}
			result.selfDestruct = json.value(u"selfDestruct"_q).toInt();
			const auto deleteColor = json.value(u"deleteIconColor"_q).toString();
			if (!deleteColor.isEmpty()) {
				result.deleteIconColor = deleteColor;
			}
			const auto editColor = json.value(u"editIconColor"_q).toString();
			if (!editColor.isEmpty()) {
				result.editIconColor = editColor;
			}
			const auto readBool = [&](const QString &key) {
				return json.value(key).toBool();
			};
			result.hideAds = readBool(u"hideAds"_q);
			result.hideOnline = readBool(u"hideOnline"_q);
			result.hideOthersTyping = readBool(u"hideOthersTyping"_q);
			result.noEmojiEffects = readBool(u"noEmojiEffects"_q);
			result.noGifAutoplay = readBool(u"noGifAutoplay"_q);
			result.plainEmoji = readBool(u"plainEmoji"_q);
			result.disableAnimations = readBool(u"disableAnimations"_q);
			result.secondsInTime = readBool(u"secondsInTime"_q);
			result.copyIdMenu = readBool(u"copyIdMenu"_q);
			result.hideOthersOnline = readBool(u"hideOthersOnline"_q);
			result.hidePhone = readBool(u"hidePhone"_q);
			result.hideLastSeen = readBool(u"hideLastSeen"_q);
			result.copyPostLink = readBool(u"copyPostLink"_q);
			result.savePhotos = readBool(u"savePhotos"_q);
			result.viewOnceAnytime = readBool(u"viewOnceAnytime"_q);
			result.keepDeletedInChat = readBool(u"keepDeletedInChat"_q);
			result.showForwardSource = readBool(u"showForwardSource"_q);
			result.hideForwardCaption = readBool(u"hideForwardCaption"_q);
			result.autoCopyText = readBool(u"autoCopyText"_q);
			result.hideScamBadge = readBool(u"hideScamBadge"_q);
			result.unlimitFolders = readBool(u"unlimitFolders"_q);
			result.showAllReactions = readBool(u"showAllReactions"_q);
			result.noChatEffects = readBool(u"noChatEffects"_q);
			result.bigEmojiOff = readBool(u"bigEmojiOff"_q);
			result.hdVideoSend = readBool(u"hdVideoSend"_q);
		}
		return result;
	}();
	return settings;
}

inline void Save() {
	const auto &settings = Current();
	auto json = QJsonObject();
	json.insert(u"ghost"_q, settings.ghost);
	json.insert(u"antiDelete"_q, settings.antiDelete);
	json.insert(u"antiEdit"_q, settings.antiEdit);
	json.insert(u"silentSend"_q, settings.silentSend);
	json.insert(u"hideTyping"_q, settings.hideTyping);
	json.insert(u"userBot"_q, settings.userBot);
	json.insert(u"selfDestruct"_q, settings.selfDestruct);
	json.insert(u"deleteIconColor"_q, settings.deleteIconColor);
	json.insert(u"editIconColor"_q, settings.editIconColor);
	json.insert(u"hideAds"_q, settings.hideAds);
	json.insert(u"hideOnline"_q, settings.hideOnline);
	json.insert(u"hideOthersTyping"_q, settings.hideOthersTyping);
	json.insert(u"noEmojiEffects"_q, settings.noEmojiEffects);
	json.insert(u"noGifAutoplay"_q, settings.noGifAutoplay);
	json.insert(u"plainEmoji"_q, settings.plainEmoji);
	json.insert(u"disableAnimations"_q, settings.disableAnimations);
	json.insert(u"secondsInTime"_q, settings.secondsInTime);
	json.insert(u"copyIdMenu"_q, settings.copyIdMenu);
	json.insert(u"hideOthersOnline"_q, settings.hideOthersOnline);
	json.insert(u"hidePhone"_q, settings.hidePhone);
	json.insert(u"hideLastSeen"_q, settings.hideLastSeen);
	json.insert(u"copyPostLink"_q, settings.copyPostLink);
	json.insert(u"savePhotos"_q, settings.savePhotos);
	json.insert(u"viewOnceAnytime"_q, settings.viewOnceAnytime);
	json.insert(u"keepDeletedInChat"_q, settings.keepDeletedInChat);
	json.insert(u"showForwardSource"_q, settings.showForwardSource);
	json.insert(u"hideForwardCaption"_q, settings.hideForwardCaption);
	json.insert(u"autoCopyText"_q, settings.autoCopyText);
	json.insert(u"hideScamBadge"_q, settings.hideScamBadge);
	json.insert(u"unlimitFolders"_q, settings.unlimitFolders);
	json.insert(u"showAllReactions"_q, settings.showAllReactions);
	json.insert(u"noChatEffects"_q, settings.noChatEffects);
	json.insert(u"bigEmojiOff"_q, settings.bigEmojiOff);
	json.insert(u"hdVideoSend"_q, settings.hdVideoSend);
	QDir().mkpath(cWorkingDir() + u"tdata"_q);
	auto file = QFile(SettingsFilePath());
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(json).toJson());
	}
}

inline bool Ghost() {
	return Current().ghost;
}

inline bool AntiDelete() {
	return Current().antiDelete;
}

inline bool AntiEdit() {
	return Current().antiEdit;
}

inline bool SilentSend() {
	return Current().silentSend;
}

inline bool HideTyping() {
	return Current().hideTyping;
}

inline bool UserBotEnabled() {
	return Current().userBot;
}

inline int SelfDestruct() {
	return Current().selfDestruct;
}

inline bool HideAds() {
	return Current().hideAds;
}

inline bool HideOnline() {
	return Current().hideOnline;
}

inline bool HideOthersTyping() {
	return Current().hideOthersTyping;
}

inline bool NoEmojiEffects() {
	return Current().noEmojiEffects;
}

inline bool NoGifAutoplay() {
	return Current().noGifAutoplay;
}

inline bool PlainEmoji() {
	return Current().plainEmoji;
}

inline bool DisableAnimations() {
	return Current().disableAnimations;
}

inline bool SecondsInTime() {
	return Current().secondsInTime;
}

inline bool CopyIdMenu() {
	return Current().copyIdMenu;
}

inline bool HideOthersOnline() {
	return Current().hideOthersOnline;
}

inline bool HidePhone() {
	return Current().hidePhone;
}

inline bool HideLastSeen() {
	return Current().hideLastSeen;
}

inline bool CopyPostLink() {
	return Current().copyPostLink;
}

inline bool SavePhotos() {
	return Current().savePhotos;
}

inline bool ViewOnceAnytime() {
	return Current().viewOnceAnytime;
}

inline bool KeepDeletedInChat() {
	return Current().keepDeletedInChat;
}

inline bool ShowForwardSource() {
	return Current().showForwardSource;
}

inline bool HideForwardCaption() {
	return Current().hideForwardCaption;
}

inline bool AutoCopyText() {
	return Current().autoCopyText;
}

inline bool HideScamBadge() {
	return Current().hideScamBadge;
}

inline bool UnlimitFolders() {
	return Current().unlimitFolders;
}

inline bool ShowAllReactions() {
	return Current().showAllReactions;
}

inline bool NoChatEffects() {
	return Current().noChatEffects;
}

inline bool BigEmojiOff() {
	return Current().bigEmojiOff;
}

inline bool HdVideoSend() {
	return Current().hdVideoSend;
}

inline void SetSilentSend(bool value) {
	Current().silentSend = value;
	Save();
}

inline void SetHideTyping(bool value) {
	Current().hideTyping = value;
	Save();
}

inline void SetUserBotEnabled(bool value) {
	Current().userBot = value;
	Save();
}

inline void SetSelfDestruct(int value) {
	Current().selfDestruct = value;
	Save();
}

inline void SetGhost(bool value) {
	Current().ghost = value;
	Save();
}

inline void SetAntiDelete(bool value) {
	Current().antiDelete = value;
	Save();
}

inline void SetAntiEdit(bool value) {
	Current().antiEdit = value;
	Save();
}

inline void SetBool(QStringView key, bool value) {
	auto apply = [&](auto &&member) {
		member = value;
		Save();
	};
	const auto k = key.toString();
	if (k == u"hideAds") apply(Current().hideAds);
	else if (k == u"hideOnline") apply(Current().hideOnline);
	else if (k == u"hideOthersTyping") apply(Current().hideOthersTyping);
	else if (k == u"noEmojiEffects") apply(Current().noEmojiEffects);
	else if (k == u"noGifAutoplay") apply(Current().noGifAutoplay);
	else if (k == u"plainEmoji") apply(Current().plainEmoji);
	else if (k == u"disableAnimations") apply(Current().disableAnimations);
	else if (k == u"secondsInTime") apply(Current().secondsInTime);
	else if (k == u"copyIdMenu") apply(Current().copyIdMenu);
	else if (k == u"hideOthersOnline") apply(Current().hideOthersOnline);
	else if (k == u"hidePhone") apply(Current().hidePhone);
	else if (k == u"hideLastSeen") apply(Current().hideLastSeen);
	else if (k == u"copyPostLink") apply(Current().copyPostLink);
	else if (k == u"savePhotos") apply(Current().savePhotos);
	else if (k == u"viewOnceAnytime") apply(Current().viewOnceAnytime);
	else if (k == u"keepDeletedInChat") apply(Current().keepDeletedInChat);
	else if (k == u"showForwardSource") apply(Current().showForwardSource);
	else if (k == u"hideForwardCaption") apply(Current().hideForwardCaption);
	else if (k == u"autoCopyText") apply(Current().autoCopyText);
	else if (k == u"hideScamBadge") apply(Current().hideScamBadge);
	else if (k == u"unlimitFolders") apply(Current().unlimitFolders);
	else if (k == u"showAllReactions") apply(Current().showAllReactions);
	else if (k == u"noChatEffects") apply(Current().noChatEffects);
	else if (k == u"bigEmojiOff") apply(Current().bigEmojiOff);
	else if (k == u"hdVideoSend") apply(Current().hdVideoSend);
}

inline QColor DeleteIconColor() {
	return QColor(Current().deleteIconColor);
}

inline QColor EditIconColor() {
	return QColor(Current().editIconColor);
}

inline void SetDeleteIconColor(QString value) {
	Current().deleteIconColor = std::move(value);
	Save();
}

inline void SetEditIconColor(QString value) {
	Current().editIconColor = std::move(value);
	Save();
}

using EditKey = std::pair<uint64, int64>;

inline EditKey EditKeyFor(FullMsgId id) {
	return { id.peer.value, id.msg.bare };
}

inline std::map<EditKey, std::vector<EditRecord>> &EditsStorage() {
	static auto edits = std::map<EditKey, std::vector<EditRecord>>();
	return edits;
}

inline void AddEdit(FullMsgId id, QString oldText, QString newText) {
	EditsStorage()[EditKeyFor(id)].push_back({
		QDateTime::currentDateTime(),
		std::move(oldText),
		std::move(newText),
	});
}

inline bool HasEdits(FullMsgId id) {
	const auto &storage = EditsStorage();
	const auto i = storage.find(EditKeyFor(id));
	return (i != storage.end()) && !i->second.empty();
}

inline const std::vector<EditRecord> *EditsFor(FullMsgId id) {
	const auto &storage = EditsStorage();
	const auto i = storage.find(EditKeyFor(id));
	return (i != storage.end()) ? &i->second : nullptr;
}

} // namespace Mod
