/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#pragma once

#include "mod/mod_settings.h"

#include "lang/lang_keys.h"
#include "rpl/producer.h"
#include "settings/settings_common.h"
#include "styles/style_settings.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/buttons.h"
#include "window/window_session_controller.h"

#include <utility>
#include <vector>

namespace Mod {

struct IconColorOption {
	QString name;
	QString value;
};

inline const std::vector<IconColorOption> &IconColorOptions() {
	static const auto result = std::vector<IconColorOption>{
		{ u"Серый"_q, u"#8a8f99"_q },
		{ u"Белый"_q, u"#ffffff"_q },
		{ u"Красный"_q, u"#e53935"_q },
		{ u"Оранжевый"_q, u"#fb8c00"_q },
		{ u"Жёлтый"_q, u"#fdd835"_q },
		{ u"Зелёный"_q, u"#43a047"_q },
		{ u"Синий"_q, u"#1e88e5"_q },
		{ u"Фиолетовый"_q, u"#8e24aa"_q },
	};
	return result;
}

inline void ShowColorPicker(
		not_null<Window::SessionController*> controller,
		bool forDelete) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(forDelete
			? u"Цвет корзины"_q
			: u"Цвет карандаша"_q));
		for (const auto &option : IconColorOptions()) {
			const auto value = option.value;
			const auto button = box->addRow(
				object_ptr<Ui::SettingsButton>(
					box,
					rpl::single(option.name),
					st::settingsButton));
			button->setClickedCallback([=] {
				if (forDelete) {
					SetDeleteIconColor(value);
				} else {
					SetEditIconColor(value);
				}
				box->closeBox();
			});
		}
		box->addButton(tr::lng_cancel(), [=] {
			box->closeBox();
		});
	}));
}

inline void ShowIconColorsBox(
		not_null<Window::SessionController*> controller) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(u"Цвет значков"_q));
		const auto add = [&](QString title, bool forDelete) {
			const auto button = box->addRow(
				object_ptr<Ui::SettingsButton>(
					box,
					rpl::single(std::move(title)),
					st::settingsButton));
			button->setClickedCallback([=] {
				box->closeBox();
				ShowColorPicker(controller, forDelete);
			});
		};
		add(u"Цвет корзины"_q, true);
		add(u"Цвет карандаша"_q, false);
		box->addButton(tr::lng_close(), [=] {
			box->closeBox();
		});
	}));
}

inline void ShowSettingsBox(
		not_null<Window::SessionController*> controller) {
	controller->show(Box([=](not_null<Ui::GenericBox*> box) {
		box->setTitle(rpl::single(u"StaticGram"_q));
		const auto addToggle = [&](
				QString title,
				bool value,
				auto setter) {
			const auto button = box->addRow(
				object_ptr<Ui::SettingsButton>(
					box,
					rpl::single(title + (value
						? u" — включено"_q
						: u" — выключено"_q)),
					st::settingsButton));
			button->setClickedCallback([=] {
				setter(!value);
				box->closeBox();
				ShowSettingsBox(controller);
			});
		};
		addToggle(
			u"Режим призрака"_q,
			Ghost(),
			[](bool value) { SetGhost(value); });
		addToggle(
			u"Анти-удаление"_q,
			AntiDelete(),
			[](bool value) { SetAntiDelete(value); });
		addToggle(
			u"Анти-правка"_q,
			AntiEdit(),
			[](bool value) { SetAntiEdit(value); });
		const auto colors = box->addRow(
			object_ptr<Ui::SettingsButton>(
				box,
				rpl::single(u"Цвет значков"_q),
				st::settingsButton));
		colors->setClickedCallback([=] {
			box->closeBox();
			ShowIconColorsBox(controller);
		});
		box->addButton(tr::lng_close(), [=] {
			box->closeBox();
		});
	}));
}

} // namespace Mod
