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
