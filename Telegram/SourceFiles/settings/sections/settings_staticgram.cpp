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
#include "ui/power_saving.h"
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
	Ui::AddSubsectionTitle(content, rpl::single(u"Возможности"_q));

	const auto toggle = [](
			not_null<Ui::VerticalLayout*> container,
			QString title,
			const style::icon *icon,
			bool value,
			QString key) {
		AddToggleRow(
			container,
			rpl::single(title),
			icon,
			value,
			[key](bool v) {
				const auto k = key;
				if (!k.isEmpty()) {
					k[0] = k[0].toLower();
				}
				Mod::SetBool(k, v);
				if (k == u"disableAnimations"_q) {
					auto flags = PowerSaving::Current();
					if (v) {
						flags |= PowerSaving::kAnimations;
					} else {
						flags &= ~PowerSaving::Flags(
							PowerSaving::kAnimations);
					}
					PowerSaving::Set(flags);
				}
			});
	};
#define MOD_TOGGLE(name, title, icon) toggle( \
	content, \
	title, \
	icon, \
	Mod::name(), \
	QString::fromUtf16(u"" #name))

	Ui::AddSubsectionTitle(content, rpl::single(u"Приватность"_q));
	MOD_TOGGLE(HideAds, u"Скрыть рекламу"_q, &st::menuIconUserHide);
	MOD_TOGGLE(HideOnline, u"Всегда офлайн"_q, &st::menuIconStealthLocked);
	MOD_TOGGLE(
		HideOthersTyping,
		u"Скрывать «печатает…» других"_q,
		&st::menuIconMuteFor);
	MOD_TOGGLE(
		HideOthersOnline,
		u"Скрывать «в сети» других"_q,
		&st::menuIconGroupsHide);
	MOD_TOGGLE(HidePhone, u"Скрывать телефон в профилях"_q, &st::menuIconInfo);
	MOD_TOGGLE(
		HideLastSeen,
		u"Скрывать «был(а) недавно»"_q,
		&st::menuIconMute);
	MOD_TOGGLE(
		HideScamBadge,
		u"Скрывать значок «мошенник»"_q,
		&st::menuIconAntispam);

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Внешний вид"_q));
	MOD_TOGGLE(
		NoEmojiEffects,
		u"Без эмодзи-эффектов"_q,
		&st::menuIconEmoji);
	MOD_TOGGLE(
		NoGifAutoplay,
		u"Не проигрывать GIF автоматически"_q,
		&st::menuIconVideoChat);
	MOD_TOGGLE(
		PlainEmoji,
		u"Большие эмодзи как обычные"_q,
		&st::menuIconEmojiObjects);
	MOD_TOGGLE(
		DisableAnimations,
		u"Отключить анимации интерфейса"_q,
		&st::menuIconPowerUsage);
	MOD_TOGGLE(
		SecondsInTime,
		u"Время с секундами"_q,
		&st::menuIconTimer);
	MOD_TOGGLE(BigEmojiOff, u"Не увеличивать эмодзи"_q, &st::menuIconEmoji);
	MOD_TOGGLE(
		NoChatEffects,
		u"Без фоновых эффектов чата"_q,
		&st::menuIconSpoiler);

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Сообщения"_q));
	MOD_TOGGLE(CopyIdMenu, u"«Копировать ID» в меню"_q, &st::menuIconCopy);
	MOD_TOGGLE(
		CopyPostLink,
		u"«Копировать ссылку на пост»"_q,
		&st::menuIconLink);
	MOD_TOGGLE(
		SavePhotos,
		u"«Сохранить в мои заметки» у фото"_q,
		&st::menuIconSavedMessages);
	MOD_TOGGLE(
		AutoCopyText,
		u"Копировать выделенный текст по Ctrl+Shift+C"_q,
		&st::menuIconCopy);
	MOD_TOGGLE(
		HideForwardCaption,
		u"Скрывать подпись у пересылок"_q,
		&st::menuIconCaptionHide);
	MOD_TOGGLE(
		ShowForwardSource,
		u"Показывать источник пересылки"_q,
		&st::menuIconForward);
	MOD_TOGGLE(
		HdVideoSend,
		u"Отправлять видео в HD"_q,
		&st::menuIconQualityHigh);

	Ui::AddSkip(content);
	Ui::AddSubsectionTitle(content, rpl::single(u"Прочее"_q));
	MOD_TOGGLE(
		ViewOnceAnytime,
		u"Просматривать фото/видео «один раз» бесконечно"_q,
		&st::menuIconPhoto);
	MOD_TOGGLE(
		KeepDeletedInChat,
		u"Анти-удаление: оставлять в чате"_q,
		&st::menuIconDelete);
	MOD_TOGGLE(
		UnlimitFolders,
		u"Без лимита папок"_q,
		&st::menuIconAddToFolder);
	MOD_TOGGLE(
		ShowAllReactions,
		u"Все реакции доступны"_q,
		&st::menuIconReactions);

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
