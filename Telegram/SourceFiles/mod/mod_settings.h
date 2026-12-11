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
