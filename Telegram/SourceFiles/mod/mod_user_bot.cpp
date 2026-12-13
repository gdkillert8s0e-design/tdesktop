/*
This file is part of Telegram Desktop,
the official desktop application for the Telegram messaging service.

For license and copyright information please follow this link:
https://github.com/telegramdesktop/tdesktop/blob/master/LEGAL
*/
#include "mod/mod_user_bot.h"

#include "api/api_common.h"
#include "apiwrap.h"
#include "data/data_user.h"
#include "history/history.h"
#include "main/main_session.h"
#include "mod/mod_settings.h"

#include <QtCore/QDate>
#include <QtCore/QDateTime>
#include <QtCore/QRandomGenerator>
#include <QtCore/QRegularExpression>
#include <QtCore/QStringList>
#include <QtCore/QTime>
#include <QtCore/QTimer>
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace Mod::UserBot {
namespace {

constexpr auto kInterval = 400;
constexpr auto kMaxCount = 50;

[[nodiscard]] QString RandomOf(const QStringList &list) {
	if (list.isEmpty()) {
		return QString();
	}
	return list[int(QRandomGenerator::global()->bounded(uint32(list.size())))];
}

[[nodiscard]] int RandomBetween(int from, int to) {
	if (to <= from) {
		return from;
	}
	return from + int(QRandomGenerator::global()->bounded(uint32(to - from + 1)));
}

class Sender final : public QObject {
public:
	Sender(
		not_null<Main::Session*> session,
		not_null<History*> history,
		QStringList texts,
		int interval,
		int delayBefore)
	: QObject(nullptr)
	, _session(session)
	, _history(history)
	, _texts(std::move(texts))
	, _interval(interval)
	, _delayBefore(delayBefore) {
	}

	void start() {
		if (_delayBefore > 0) {
			QTimer::singleShot(_delayBefore, this, [this] {
				step();
			});
		} else {
			step();
		}
	}

private:
	void step() {
		if (_texts.isEmpty()) {
			deleteLater();
			return;
		}
		auto text = _texts.takeFirst();
		auto action = Api::SendAction(_history);
		auto message = Api::MessageToSend(action);
		message.textWithTags.text = std::move(text);
		_session->api().sendMessage(std::move(message));
		if (_texts.isEmpty()) {
			deleteLater();
			return;
		}
		QTimer::singleShot(_interval, this, [this] {
			step();
		});
	}

	const not_null<Main::Session*> _session;
	const not_null<History*> _history;
	QStringList _texts;
	const int _interval = kInterval;
	const int _delayBefore = 0;

};

class Calc {
public:
	explicit Calc(QString expression)
	: _text(std::move(expression)) {
	}

	[[nodiscard]] std::optional<double> evaluate() {
		_pos = 0;
		const auto value = expression();
		skipSpaces();
		if (!_ok || _pos != _text.size()) {
			return std::nullopt;
		}
		return value;
	}

private:
	[[nodiscard]] double expression() {
		auto value = term();
		while (_ok) {
			skipSpaces();
			if (eat(QChar('+'))) {
				value += term();
			} else if (eat(QChar('-'))) {
				value -= term();
			} else {
				break;
			}
		}
		return value;
	}

	[[nodiscard]] double term() {
		auto value = power();
		while (_ok) {
			skipSpaces();
			if (eat(QChar('*'))) {
				value *= power();
			} else if (eat(QChar('/'))) {
				const auto right = power();
				if (std::abs(right) < 1e-12) {
					_ok = false;
					return 0.;
				}
				value /= right;
			} else {
				break;
			}
		}
		return value;
	}

	[[nodiscard]] double power() {
		auto value = unary();
		skipSpaces();
		if (eat(QChar('^'))) {
			value = std::pow(value, unary());
		}
		return value;
	}

	[[nodiscard]] double unary() {
		skipSpaces();
		if (eat(QChar('-'))) {
			return -unary();
		}
		return atom();
	}

	[[nodiscard]] double atom() {
		skipSpaces();
		if (eat(QChar('('))) {
			const auto value = expression();
			skipSpaces();
			if (!eat(QChar(')'))) {
				_ok = false;
			}
			return value;
		}
		const auto start = _pos;
		auto point = false;
		while (_pos < _text.size()) {
			const auto ch = _text[_pos];
			if (ch.isDigit()) {
				++_pos;
			} else if (ch == QChar('.') || ch == QChar(',')) {
				if (point) {
					break;
				}
				point = true;
				++_pos;
			} else {
				break;
			}
		}
		if (_pos == start) {
			_ok = false;
			return 0.;
		}
		auto value = 0.;
		auto ok = false;
		auto number = _text.mid(start, _pos - start);
		number.replace(QChar(','), QChar('.'));
		value = number.toDouble(&ok);
		if (!ok) {
			_ok = false;
		}
		return value;
	}

	void skipSpaces() {
		while (_pos < _text.size() && _text[_pos].isSpace()) {
			++_pos;
		}
	}

	[[nodiscard]] bool eat(QChar ch) {
		skipSpaces();
		if (_pos < _text.size() && _text[_pos] == ch) {
			++_pos;
			return true;
		}
		return false;
	}

	QString _text;
	int _pos = 0;
	bool _ok = true;

};

[[nodiscard]] QString FormatNumber(double value) {
	if (std::abs(value - std::round(value)) < 1e-9
		&& std::abs(value) < 1e15) {
		return QString::number(qint64(std::round(value)));
	}
	return QString::number(value, 'g', 10);
}

[[nodiscard]] QString MakePassword(int length) {
	static const auto alphabet = u"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%&*-_?"_q;
	while (true) {
		auto result = QString();
		auto digits = false;
		auto upper = false;
		auto lower = false;
		for (auto i = 0; i != length; ++i) {
			const auto ch = alphabet[int(
				QRandomGenerator::global()->bounded(uint32(alphabet.size())))];
			digits = digits || ch.isDigit();
			upper = upper || ch.isUpper();
			lower = lower || ch.isLower();
			result.append(ch);
		}
		if (digits && upper && lower) {
			return result;
		}
	}
}

[[nodiscard]] QString Reversed(QString text) {
	std::reverse(text.begin(), text.end());
	return text;
}

[[nodiscard]] QString HelpText() {
	return u"StaticGram · пользовательский бот\n\n"_q
		+ u"Спам и рассылка:\n"_q
		+ u".spam N текст — отправить текст N раз\n"_q
		+ u".cspam текст — 20 сообщений подряд\n"_q
		+ u".dspam пауза кол-во текст — с задержкой и нумерацией\n\n"_q
		+ u"Инструменты:\n"_q
		+ u".ping · .id · .time · .whoami · .chars текст\n"_q
		+ u".calc 2+2*5 · .percent 200 15 · .convert 5 km\n"_q
		+ u".words текст · .reverse текст · .upper текст · .lower текст\n"_q
		+ u".pass 20 · .remind 10m текст\n\n"_q
		+ u"Развлечения:\n"_q
		+ u".roll [n] · .choose a | b · .flip · .rps камень\n"_q
		+ u".8ball вопрос · .truth · .fortune · .slots · .wordchain\n\n"_q
		+ u"Служебное:\n"_q
		+ u".menu · .help · .clean"_q;
}

struct Reply {
	QStringList texts;
	int interval = kInterval;
	int delayBefore = 0;
};

[[nodiscard]] bool Execute(
		not_null<Main::Session*> session,
		not_null<History*> history,
		const QString &command,
		const QString &args,
		Reply &out) {
	const auto lower = command.toLower();
	if (lower == u"help"_q || lower == u"h"_q
		|| lower == u"menu"_q || lower == u"m"_q
		|| lower == u"start"_q) {
		out.texts = { HelpText() };
		return true;
	} else if (lower == u"ping"_q) {
		out.texts = { u"StaticGram на связи."_q };
		return true;
	} else if (lower == u"clean"_q) {
		return true;
	} else if (lower == u"spam"_q) {
		const auto parts = args.split(
			QRegularExpression(u"\\s+"_q),
			Qt::SkipEmptyParts);
		if (parts.size() < 2) {
			out.texts = { u"Использование: .spam [кол-во] [текст]"_q };
			return true;
		}
		auto ok = false;
		const auto count = parts.front().toInt(&ok);
		auto body = parts.mid(1).join(QChar(' ')).trimmed();
		if (!ok || count <= 0 || body.isEmpty()) {
			out.texts = { u"Использование: .spam [кол-во] [текст]"_q };
			return true;
		}
		for (auto i = 0; i != std::min(count, kMaxCount); ++i) {
			out.texts.push_back(body);
		}
		return true;
	} else if (lower == u"cspam"_q) {
		if (args.isEmpty()) {
			out.texts = { u"Использование: .cspam [текст]"_q };
			return true;
		}
		for (auto i = 0; i != 20; ++i) {
			out.texts.push_back(args);
		}
		return true;
	} else if (lower == u"dspam"_q) {
		const auto parts = args.split(
			QRegularExpression(u"\\s+"_q),
			Qt::SkipEmptyParts);
		if (parts.size() < 3) {
			out.texts = { u"Использование: .dspam [пауза] [кол-во] [текст]"_q };
			return true;
		}
		auto okDelay = false;
		auto okCount = false;
		const auto delay = std::min(parts[0].toDouble(&okDelay), 10.);
		const auto count = parts[1].toInt(&okCount);
		const auto body = parts.mid(2).join(QChar(' ')).trimmed();
		if (!okDelay || !okCount || count <= 0 || body.isEmpty()) {
			out.texts = { u"Использование: .dspam [пауза] [кол-во] [текст]"_q };
			return true;
		}
		const auto total = std::min(count, kMaxCount);
		for (auto i = 1; i <= total; ++i) {
			out.texts.push_back(body
				+ u" ("_q
				+ QString::number(i)
				+ u"/"_q
				+ QString::number(total)
				+ u")"_q);
		}
		out.interval = std::max(int(delay * 1000.), 100);
		return true;
	} else if (lower == u"id"_q) {
		out.texts = { u"Чат: "_q + QString::number(history->peer->id.value)
			+ u"\nВы: "_q + QString::number(session->user()->id.value) };
		return true;
	} else if (lower == u"time"_q || lower == u"now"_q) {
		out.texts = { u"Время: "_q
			+ QTime::currentTime().toString(u"HH:mm:ss"_q)
			+ u"\nДата: "_q
			+ QDate::currentDate().toString(u"dd.MM.yyyy"_q) };
		return true;
	} else if (lower == u"whoami"_q) {
		out.texts = { u"Ваш профиль\nID: "_q
			+ QString::number(session->user()->id.value)
			+ u"\nИмя: "_q
			+ session->user()->name() };
		return true;
	} else if (lower == u"roll"_q || lower == u"dice"_q) {
		auto ok = false;
		const auto sides = args.isEmpty()
			? 6
			: std::clamp(args.toInt(&ok), 2, 1000);
		out.texts = { u"Выпало: "_q
			+ QString::number(RandomBetween(1, ok ? sides : 6))
			+ u" из "_q
			+ QString::number(ok ? sides : 6) };
		return true;
	} else if (lower == u"choose"_q) {
		auto options = QStringList();
		for (const auto &part : args.split(QChar('|'))) {
			const auto trimmed = part.trimmed();
			if (!trimmed.isEmpty()) {
				options.push_back(trimmed);
			}
		}
		if (options.size() < 2) {
			out.texts = { u"Использование: .choose вариант 1 | вариант 2"_q };
			return true;
		}
		out.texts = { u"Выбираю: "_q + RandomOf(options) };
		return true;
	} else if (lower == u"words"_q || lower == u"wc"_q) {
		if (args.isEmpty()) {
			out.texts = { u"Использование: .words [текст]"_q };
			return true;
		}
		const auto words = args.split(
			QRegularExpression(u"\\s+"_q),
			Qt::SkipEmptyParts).size();
		out.texts = { u"Слов: "_q + QString::number(words)
			+ u"\nСимволов: "_q + QString::number(args.size()) };
		return true;
	} else if (lower == u"percent"_q) {
		const auto parts = args.split(
			QRegularExpression(u"\\s+"_q),
			Qt::SkipEmptyParts);
		if (parts.size() != 2) {
			out.texts = { u"Использование: .percent число процент"_q };
			return true;
		}
		auto ok = false;
		auto numberText = parts[0];
		auto percentText = parts[1];
		numberText.replace(QChar(','), QChar('.'));
		percentText.replace(QChar(','), QChar('.'));
		const auto number = numberText.toDouble(&ok);
		const auto percent = percentText.toDouble(&ok);
		out.texts = { ok
			? (QString::number(number) + u" от "_q
				+ QString::number(percent) + u"% = "_q
				+ FormatNumber(number * percent / 100.))
			: u"Введи два числа"_q };
		return true;
	} else if (lower == u"convert"_q || lower == u"conv"_q) {
		const auto parts = args.split(
			QRegularExpression(u"\\s+"_q),
			Qt::SkipEmptyParts);
		if (parts.size() != 2) {
			out.texts = { u"Использование: .convert число единица\nПример: .convert 5 km"_q };
			return true;
		}
		auto ok = false;
		auto valueText = parts[0];
		valueText.replace(QChar(','), QChar('.'));
		const auto value = valueText.toDouble(&ok);
		const auto unit = parts[1].toLower();
		const auto factors = std::map<QString, std::pair<double, QString>>{
			{ u"km"_q, { 1000., u"м"_q } },
			{ u"км"_q, { 1000., u"м"_q } },
			{ u"m"_q, { 100., u"см"_q } },
			{ u"м"_q, { 100., u"см"_q } },
			{ u"kg"_q, { 1000., u"г"_q } },
			{ u"кг"_q, { 1000., u"г"_q } },
			{ u"h"_q, { 60., u"мин"_q } },
			{ u"ч"_q, { 60., u"мин"_q } },
		};
		const auto i = factors.find(unit);
		if (!ok || i == end(factors)) {
			out.texts = { u"Поддержка: km/км, m/м, kg/кг, h/ч"_q };
			return true;
		}
		out.texts = { QString::number(value) + u" "_q + unit
			+ u" = "_q + FormatNumber(value * i->second.first)
			+ u" "_q + i->second.second };
		return true;
	} else if (lower == u"reverse"_q || lower == u"rev"_q) {
		out.texts = { args.isEmpty()
			? u"Использование: .reverse текст"_q
			: (u"Наоборот:\n"_q + Reversed(args)) };
		return true;
	} else if (lower == u"upper"_q) {
		out.texts = { args.isEmpty()
			? u"Использование: .upper текст"_q
			: (u"Результат:\n"_q + args.toUpper()) };
		return true;
	} else if (lower == u"lower"_q) {
		out.texts = { args.isEmpty()
			? u"Использование: .lower текст"_q
			: (u"Результат:\n"_q + args.toLower()) };
		return true;
	} else if (lower == u"calc"_q) {
		const auto value = Calc(args).evaluate();
		out.texts = { value
			? (u"Ответ: "_q + FormatNumber(*value))
			: u"Неподдерживаемое выражение."_q };
		return true;
	} else if (lower == u"chars"_q) {
		out.texts = { u"Символов: "_q + QString::number(args.size())
			+ u", строк: "_q
			+ QString::number(args.count(QChar('\n')) + 1) };
		return true;
	} else if (lower == u"flip"_q) {
		out.texts = { u"Монетка подброшена!\nРезультат: "_q
			+ RandomOf({ u"Орёл"_q, u"Решка"_q }) };
		return true;
	} else if (lower == u"pass"_q || lower == u"password"_q) {
		auto ok = false;
		const auto length = args.isEmpty()
			? 16
			: std::clamp(args.toInt(&ok), 6, 64);
		out.texts = { u"Пароль ("_q + QString::number(length) + u"):\n"_q
			+ MakePassword(length) };
		return true;
	} else if (lower == u"rps"_q) {
		const auto moves = std::map<QString, QString>{
			{ u"камень"_q, u"rock"_q },
			{ u"rock"_q, u"rock"_q },
			{ u"ножницы"_q, u"scissors"_q },
			{ u"scissors"_q, u"scissors"_q },
			{ u"бумага"_q, u"paper"_q },
			{ u"paper"_q, u"paper"_q },
		};
		const auto names = std::map<QString, QString>{
			{ u"rock"_q, u"Камень ✊"_q },
			{ u"scissors"_q, u"Ножницы ✂️"_q },
			{ u"paper"_q, u"Бумага 📄"_q },
		};
		const auto move = moves.find(args.toLower());
		if (move == end(moves)) {
			out.texts = { u"КНБ\nИспользование: .rps камень | ножницы | бумага"_q };
			return true;
		}
		const auto mine = move->second;
		const auto theirs = RandomOf({
			u"rock"_q, u"scissors"_q, u"paper"_q });
		const auto wins = (mine == u"rock"_q && theirs == u"scissors"_q)
			|| (mine == u"scissors"_q && theirs == u"paper"_q)
			|| (mine == u"paper"_q && theirs == u"rock"_q);
		const auto result = (mine == theirs)
			? u"Ничья"_q
			: (wins ? u"Победа"_q : u"Проигрыш"_q);
		out.texts = { u"КНБ\n\nТы: "_q + names.at(mine)
			+ u"\nБот: "_q + names.at(theirs)
			+ u"\n\n"_q + result };
		return true;
	} else if (lower == u"8ball"_q) {
		out.texts = { (args.isEmpty() ? QString() : args + u"\n\n"_q)
			+ RandomOf({
				u"Да"_q, u"Нет"_q, u"Скорее да"_q, u"Вряд ли"_q,
				u"Спроси позже"_q, u"Без сомнений"_q,
				u"Даже не думай"_q, u"Шансы малы"_q,
				u"Определённо"_q }) };
		return true;
	} else if (lower == u"truth"_q) {
		out.texts = { RandomOf({
			u"Какой навык ты хочешь освоить?"_q,
			u"Что тебя сейчас радует?"_q,
			u"Твой самый странный страх?"_q,
			u"О чём ты мечтал в детстве?"_q,
			u"Какую песню слушаешь чаще всего?"_q,
			u"Самый смешной случай за неделю?"_q }) };
		return true;
	} else if (lower == u"fortune"_q) {
		out.texts = { RandomOf({
			u"Сегодня всё получится."_q,
			u"Тебя ждёт приятный сюрприз."_q,
			u"Лучшее решение уже рядом."_q,
			u"Не спеши — ответ придёт сам."_q,
			u"Скоро услышишь хорошую новость."_q,
			u"Смелый шаг окупится."_q }) };
		return true;
	} else if (lower == u"slots"_q) {
		const auto icons = QStringList{
			u"💎"_q, u"⭐"_q, u"👑"_q, u"⚡"_q, u"❤️"_q };
		const auto a = RandomOf(icons);
		const auto b = RandomOf(icons);
		const auto c = RandomOf(icons);
		const auto win = (a == b && b == c);
		out.texts = { a + b + c
			+ (win ? u"\n\nДжекпот!"_q : u"\n\nПовезёт в следующий раз."_q) };
		return true;
	} else if (lower == u"wordchain"_q) {
		const auto word = RandomOf({
			u"кошка"_q, u"машина"_q, u"телефон"_q, u"планета"_q,
			u"радуга"_q, u"апельсин"_q });
		out.texts = { u"Цепочка слов\n\nПервое слово: "_q + word
			+ u"\nСледующее — на букву «"_q
			+ word.back() + u"»"_q };
		return true;
	} else if (lower == u"remind"_q || lower == u"r"_q) {
		const auto match = QRegularExpression(
			u"^(\\d+)\\s*([smhdсмчд])\\w*\\s+(.+)$"_q,
			QRegularExpression::CaseInsensitiveOption
				| QRegularExpression::DotMatchesEverythingOption)
			.match(args);
		if (!match.hasMatch()) {
			out.texts = { u"Использование: .remind 10m купить хлеб\ns/m/h/d или с/м/ч/д"_q };
			return true;
		}
		const auto units = std::map<QString, int>{
			{ u"s"_q, 1 }, { u"с"_q, 1 },
			{ u"m"_q, 60 }, { u"м"_q, 60 },
			{ u"h"_q, 3600 }, { u"ч"_q, 3600 },
			{ u"d"_q, 86400 }, { u"д"_q, 86400 },
		};
		const auto unit = match.captured(2).toLower();
		const auto factor = units.at(unit);
		const auto seconds = std::min(
			match.captured(1).toInt() * factor,
			7 * 86400);
		const auto body = match.captured(3);
		out.texts = { u"Напомню через "_q
			+ match.captured(1) + match.captured(2)
			+ u":\n"_q + body };
		(new Sender(
			session,
			history,
			{ u"Напоминание\n"_q + body },
			kInterval,
			seconds * 1000))->start();
		return true;
	}
	return false;
}

} // namespace

bool TryHandle(History *history, const QString &text) {
	if (!history || !Mod::UserBotEnabled()) {
		return false;
	}
	const auto trimmed = text.trimmed();
	if (trimmed.size() < 2) {
		return false;
	}
	const auto prefix = trimmed[0];
	if (prefix != QChar('.')
		&& prefix != QChar('/')
		&& prefix != QChar('!')) {
		return false;
	}
	const auto body = trimmed.mid(1);
	const auto space = body.indexOf(QRegularExpression(u"\\s"_q));
	const auto command = (space < 0) ? body : body.left(space);
	const auto args = (space < 0) ? QString() : body.mid(space + 1).trimmed();

	auto reply = Reply();
	auto session = &history->session();
	if (!Execute(session, history, command, args, reply)) {
		return false;
	}
	if (!reply.texts.isEmpty()) {
		(new Sender(
			session,
			history,
			reply.texts,
			reply.interval,
			reply.delayBefore))->start();
	}
	return true;
}

} // namespace Mod::UserBot
