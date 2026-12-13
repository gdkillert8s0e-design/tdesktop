/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "settings/sections/settings_staticgram.h"

#include "lang/lang_keys.h"
#include "mod/mod_colors_box.h"
#include "mod/mod_settings.h"
#include "settings/settings_common.h"
#include "settings/settings_common_session.h"
#include "ui/rp_widget.h"
#include "ui/vertical_list.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/checkbox.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"

#include <array>

#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

class StaticGram final : public Section<StaticGram> {
public:
	StaticGram(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

[[nodiscard]] not_null<Button*> AddToggleRow(
		not_null<Ui::VerticalLayout*> container,
		rpl::producer<QString> title,
		const style::icon *icon,
		bool checked,
		Fn<void(bool)> changed) {
	const auto button = AddButtonWithIcon(
		container,
		std::move(title),
		st::settingsButton,
		{ icon });
	const auto [toggle, checkView] = AddSeparatedToggle(
		button,
		st::settingsButton,
		checked);
	const auto flip = [=] {
		const auto value = !checkView->checked();
		checkView->setChecked(value, anim::type::normal);
		changed(value);
	};
	button->setClickedCallback(flip);
	toggle->setClickedCallback(flip);
	return button;
}

StaticGram::StaticGram(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> StaticGram::title() {
	return rpl::single(u"StaticGram"_q);
}

void StaticGram::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	const auto controller = this->controller();

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Режим мода"_q));

	AddToggleRow(
		content,
		rpl::single(u"Режим призрака"_q),
		&st::menuIconStealth,
		Mod::Ghost(),
		[](bool value) { Mod::SetGhost(value); });
	AddToggleRow(
		content,
		rpl::single(u"Анти-удаление"_q),
		&st::menuIconDelete,
		Mod::AntiDelete(),
		[](bool value) { Mod::SetAntiDelete(value); });
	AddToggleRow(
		content,
		rpl::single(u"Анти-правка"_q),
		&st::menuIconEdit,
		Mod::AntiEdit(),
		[](bool value) { Mod::SetAntiEdit(value); });

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Отправка"_q));

	AddToggleRow(
		content,
		rpl::single(u"Тихие сообщения"_q),
		&st::menuIconMute,
		Mod::SilentSend(),
		[](bool value) { Mod::SetSilentSend(value); });
	AddToggleRow(
		content,
		rpl::single(u"Не показывать «печатает…»"_q),
		&st::menuIconMuteFor,
		Mod::HideTyping(),
		[](bool value) { Mod::SetHideTyping(value); });

	const auto selfDestructLabel = [](int value) {
		return value > 0
			? (u"Исчезают через: "_q + QString::number(value) + u" с"_q)
			: u"Исчезающие сообщения: выкл"_q;
	};
	const auto seconds = content->lifetime().make_state<rpl::variable<QString>>(
		selfDestructLabel(Mod::SelfDestruct()));
	const auto selfDestruct = AddButtonWithIcon(
		content,
		seconds->value(),
		st::settingsButton,
		{ &st::menuIconTimer });
	selfDestruct->setClickedCallback([=] {
		const auto values = std::array<int, 5>{ 0, 5, 10, 30, 60 };
		const auto current = Mod::SelfDestruct();
		auto next = values[0];
		for (auto i = 0; i != int(values.size()); ++i) {
			if (values[i] == current) {
				next = values[(i + 1) % values.size()];
				break;
			}
		}
		*seconds = selfDestructLabel(next);
		Mod::SetSelfDestruct(next);
	});

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Пользовательский бот"_q));

	AddToggleRow(
		content,
		rpl::single(u"Команды в чате (.spam и другие)"_q),
		&st::menuIconBot,
		Mod::UserBotEnabled(),
		[](bool value) { Mod::SetUserBotEnabled(value); });
	Ui::AddDividerText(
		content,
		rpl::single(u"Наберите .help в любом чате: спам, .calc, .percent, .convert, .pass, .remind, .rps, .8ball, .fortune, .slots и другие команды."_q));

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Значки правок"_q));

	const auto colors = AddButtonWithIcon(
		content,
		rpl::single(u"Цвет значков"_q),
		st::settingsButton,
		{ &st::menuIconPalette });
	colors->setClickedCallback([=] {
		Mod::ShowIconColorsBox(controller);
	});

	Ui::AddSkip(content);
	Ui::AddDividerText(
		content,
		rpl::single(u"StaticGram · модификация Telegram Desktop. Настройки хранятся локально."_q));

	Ui::ResizeFitChild(this, content);
}

} // namespace

Type StaticGramId() {
	return StaticGram::Id();
}

} // namespace Settings
