// Local mod commands.
//
// When the user sends a message that starts with a known command (".help",
// ".calc 2+2" and so on), the message is NOT sent. The result is shown
// locally in a box, the same way the old userbot answered, but without
// any bot and without any network request.

#pragma once

#include "base/basic_types.h"

#include <QtCore/QDateTime>
#include <QtCore/QString>
#include <QtCore/QStringList>

#include <algorithm>
#include <cmath>
#include <optional>
#include <random>

namespace ModCommands {

struct Context {
	QString userName;
	quint64 userId = 0;
	quint64 chatId = 0;
};

namespace details {

inline const QString kLine = u"────────────────────"_q;

inline QString Header(const QString &icon, const QString &title) {
	return icon + u" "_q + title + u"\n"_q + kLine + u"\n"_q;
}

inline QString Usage(const QString &text) {
	return u"❌ Использование: "_q + text;
}

inline double ParseNumber(const QString &text, bool *ok) {
	return QString(text).replace(u',', u'.').toDouble(ok);
}

// Splits ".cmd rest of line" into "cmd" (lowercase, without the dot) and "rest".
inline bool SplitCommand(const QString &text, QString *cmd, QString *rest) {
	const auto t = text.trimmed();
	if (t.size() < 2 || t[0] != u'.') {
		return false;
	}
	const auto space = t.indexOf(u' ');
	if (space < 0) {
		*cmd = t.mid(1).toLower();
		*rest = QString();
	} else {
		*cmd = t.mid(1, space - 1).toLower();
		*rest = t.mid(space + 1).trimmed();
	}
	return true;
}

inline std::mt19937 &Rng() {
	static std::mt19937 gen{ std::random_device{}() };
	return gen;
}

inline QString Num(double value) {
	return QString::number(value, 'g', 12);
}

// Recursive descent parser: + - * / ^ ( ) and unary minus.
class Calc {
public:
	explicit Calc(const QString &text) : _s(text.trimmed()) {
	}

	std::optional<double> run() {
		const auto value = expr();
		skip();
		if (!value || _i != _s.size() || !std::isfinite(*value)) {
			return std::nullopt;
		}
		return value;
	}

private:
	void skip() {
		while (_i < _s.size() && _s[_i].isSpace()) {
			++_i;
		}
	}

	bool eat(QChar c) {
		skip();
		if (_i < _s.size() && _s[_i] == c) {
			++_i;
			return true;
		}
		return false;
	}

	std::optional<double> expr() {
		auto left = term();
		while (left) {
			if (eat(u'+')) {
				const auto right = term();
				if (!right) return std::nullopt;
				*left += *right;
			} else if (eat(u'-')) {
				const auto right = term();
				if (!right) return std::nullopt;
				*left -= *right;
			} else {
				break;
			}
		}
		return left;
	}

	std::optional<double> term() {
		auto left = power();
		while (left) {
			if (eat(u'*')) {
				const auto right = power();
				if (!right) return std::nullopt;
				*left *= *right;
			} else if (eat(u'/')) {
				const auto right = power();
				if (!right || *right == 0.0) return std::nullopt;
				*left /= *right;
			} else {
				break;
			}
		}
		return left;
	}

	std::optional<double> power() {
		auto base = unary();
		if (base && eat(u'^')) {
			const auto exponent = power();
			if (!exponent) return std::nullopt;
			return std::pow(*base, *exponent);
		}
		return base;
	}

	std::optional<double> unary() {
		if (eat(u'-')) {
			const auto value = unary();
			if (!value) return std::nullopt;
			return -*value;
		}
		return primary();
	}

	std::optional<double> primary() {
		if (eat(u'(')) {
			const auto value = expr();
			if (!value || !eat(u')')) return std::nullopt;
			return value;
		}
		skip();
		const auto start = _i;
		while (_i < _s.size() && (_s[_i].isDigit() || _s[_i] == u'.' || _s[_i] == u',')) {
			++_i;
		}
		if (start == _i) {
			return std::nullopt;
		}
		bool ok = false;
		const auto number = _s.mid(start, _i - start).replace(u',', u'.').toDouble(&ok);
		return ok ? std::optional<double>(number) : std::nullopt;
	}

	QString _s;
	int _i = 0;
};

inline QString Help() {
	return Header(u"✨"_q, u"Команды мода"_q)
		+ u"\n"_q
		+ u"🧭 Главное\n"_q
		+ u"  .help — это меню\n"_q
		+ u"  .ping — проверка связи\n"_q
		+ u"  .time — текущее время и дата\n\n"_q
		+ u"👤 Профиль\n"_q
		+ u"  .id — идентификаторы чата и сообщения\n"_q
		+ u"  .whoami — твой ID и имя\n\n"_q
		+ u"🧮 Вычисления\n"_q
		+ u"  .calc выражение — например .calc 2+2*5\n"_q
		+ u"  .percent число процент — например .percent 200 15\n"_q
		+ u"  .convert число единица — km, m, kg, h\n\n"_q
		+ u"🎲 Случайность\n"_q
		+ u"  .roll [граней] — бросок кубика, по умолчанию 6\n"_q
		+ u"  .flip — монетка\n"_q
		+ u"  .choose а | б | в — выбор из вариантов\n\n"_q
		+ u"✍️ Текст\n"_q
		+ u"  .upper текст — ВЕРХНИЙ РЕГИСТР\n"_q
		+ u"  .lower текст — нижний регистр\n"_q
		+ u"  .reverse текст — наоборот\n"_q
		+ u"  .chars текст — количество символов\n"_q
		+ u"  .words текст — количество слов и символов"_q;
}

} // namespace details

// Returns the text to show locally for a known command,
// or nullopt if the message is an ordinary message and must be sent.
[[nodiscard]] inline std::optional<QString> Run(
		const QString &text,
		const Context &ctx) {
	using namespace details;

	QString cmd;
	QString rest;
	if (!SplitCommand(text, &cmd, &rest)) {
		return std::nullopt;
	}

	if (cmd == u"help"_q || cmd == u"h"_q) {
		return Help();
	} else if (cmd == u"ping"_q) {
		return u"🏓 На связи. Команды работают локально, без сервера."_q;
	} else if (cmd == u"time"_q) {
		const auto now = QDateTime::currentDateTime();
		return Header(u"🕓"_q, u"Время"_q)
			+ u"Время: "_q + now.toString(u"HH:mm:ss"_q) + u"\n"_q
			+ u"Дата: "_q + now.toString(u"dd.MM.yyyy"_q);
	} else if (cmd == u"id"_q) {
		return Header(u"🆔"_q, u"Идентификаторы"_q)
			+ u"Чат: "_q + QString::number(ctx.chatId) + u"\n"_q
			+ u"Ты: "_q + QString::number(ctx.userId);
	} else if (cmd == u"whoami"_q) {
		return Header(u"👤"_q, u"Твой профиль"_q)
			+ u"ID: "_q + QString::number(ctx.userId) + u"\n"_q
			+ u"Имя: "_q + ctx.userName;
	} else if (cmd == u"flip"_q) {
		const auto heads = std::uniform_int_distribution<int>(0, 1)(Rng()) == 0;
		return Header(u"🪙"_q, u"Монетка подброшена"_q)
			+ u"Результат: "_q + (heads ? u"Орёл"_q : u"Решка"_q);
	} else if (cmd == u"roll"_q) {
		bool ok = false;
		int sides = rest.isEmpty() ? 6 : rest.toInt(&ok);
		if (!rest.isEmpty() && !ok) {
			sides = 6;
		}
		sides = std::clamp(sides, 2, 1000);
		const auto value = std::uniform_int_distribution<int>(1, sides)(Rng());
		return Header(u"🎲"_q, u"Бросок"_q)
			+ u"Выпало: "_q + QString::number(value)
			+ u" из "_q + QString::number(sides);
	} else if (cmd == u"choose"_q) {
		if (rest.isEmpty()) {
			return Usage(u".choose вариант 1 | вариант 2"_q);
		}
		QStringList options;
		for (const auto &part : rest.split(u'|')) {
			const auto option = part.trimmed();
			if (!option.isEmpty()) {
				options << option;
			}
		}
		if (options.size() < 2) {
			return u"❌ Укажи хотя бы два варианта через |"_q;
		}
		const auto index = std::uniform_int_distribution<int>(
			0,
			int(options.size()) - 1)(Rng());
		return Header(u"🎯"_q, u"Выбор"_q)
			+ u"Выбираю: "_q + options[index];
	} else if (cmd == u"percent"_q) {
		const auto args = rest.split(u' ', Qt::SkipEmptyParts);
		if (args.size() != 2) {
			return Usage(u".percent число процент"_q);
		}
		bool ok1 = false;
		bool ok2 = false;
		const auto number = ParseNumber(args[0], &ok1);
		const auto percent = ParseNumber(args[1], &ok2);
		if (!ok1 || !ok2) {
			return u"❌ Введи два числа"_q;
		}
		return Header(u"💯"_q, u"Процент"_q)
			+ Num(number) + u" от "_q + Num(percent) + u"% = "_q
			+ Num(number * percent / 100.0);
	} else if (cmd == u"convert"_q) {
		const auto args = rest.split(u' ', Qt::SkipEmptyParts);
		if (args.size() != 2) {
			return Usage(u".convert число единица\nПример: .convert 5 km"_q);
		}
		bool ok = false;
		const auto value = ParseNumber(args[0], &ok);
		if (!ok) {
			return u"❌ Первый аргумент должен быть числом"_q;
		}
		const auto unit = args[1].toLower();
		struct Rule { QString from; double factor; QString to; };
		const Rule rules[] = {
			{ u"km"_q, 1000, u"м"_q }, { u"км"_q, 1000, u"м"_q },
			{ u"m"_q, 100, u"см"_q }, { u"м"_q, 100, u"см"_q },
			{ u"kg"_q, 1000, u"г"_q }, { u"кг"_q, 1000, u"г"_q },
			{ u"h"_q, 60, u"мин"_q }, { u"ч"_q, 60, u"мин"_q },
		};
		for (const auto &rule : rules) {
			if (rule.from == unit) {
				return Header(u"📐"_q, u"Перевод"_q)
					+ Num(value) + u" "_q + unit + u" = "_q
					+ Num(value * rule.factor) + u" "_q + rule.to;
			}
		}
		return u"❌ Поддерживается: km/км, m/м, kg/кг, h/ч"_q;
	} else if (cmd == u"calc"_q) {
		if (rest.isEmpty()) {
			return Usage(u".calc 2+2*5"_q);
		}
		const auto result = Calc(rest).run();
		if (!result) {
			return u"❌ Неподдерживаемое выражение"_q;
		}
		return Header(u"🧮"_q, u"Вычисление"_q)
			+ rest + u" = "_q + Num(*result);
	} else if (cmd == u"upper"_q) {
		if (rest.isEmpty()) {
			return Usage(u".upper текст"_q);
		}
		return Header(u"🔠"_q, u"Результат"_q) + rest.toUpper();
	} else if (cmd == u"lower"_q) {
		if (rest.isEmpty()) {
			return Usage(u".lower текст"_q);
		}
		return Header(u"🔡"_q, u"Результат"_q) + rest.toLower();
	} else if (cmd == u"reverse"_q) {
		if (rest.isEmpty()) {
			return Usage(u".reverse текст"_q);
		}
		auto reversed = rest;
		std::reverse(reversed.begin(), reversed.end());
		return Header(u"🔁"_q, u"Наоборот"_q) + reversed;
	} else if (cmd == u"chars"_q) {
		const auto lines = rest.isEmpty() ? 1 : rest.count(u'\n') + 1;
		return Header(u"🔢"_q, u"Символы"_q)
			+ u"Символов: "_q + QString::number(rest.size()) + u"\n"_q
			+ u"Строк: "_q + QString::number(lines);
	} else if (cmd == u"words"_q) {
		if (rest.isEmpty()) {
			return Usage(u".words текст"_q);
		}
		const auto words = rest.split(u' ', Qt::SkipEmptyParts).size();
		return Header(u"📝"_q, u"Анализ текста"_q)
			+ u"Слов: "_q + QString::number(words) + u"\n"_q
			+ u"Символов: "_q + QString::number(rest.size());
	}
	return std::nullopt;
}

} // namespace ModCommands
