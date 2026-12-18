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
#include <QtCore/QHash>
#include <QtCore/QSet>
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

inline QString Pick(const QStringList &list) {
	return list[std::uniform_int_distribution<int>(0, int(list.size()) - 1)(Rng())];
}

inline const QStringList kBallAnswers = {
	u"Да"_q, u"Нет"_q, u"Скорее да"_q, u"Вряд ли"_q, u"Спроси позже"_q,
	u"Без сомнений"_q, u"Даже не думай"_q, u"Звёзды говорят — да"_q,
	u"Шансы малы"_q, u"Определённо"_q,
};
inline const QStringList kFortunes = {
	u"Сегодня всё получится."_q, u"Тебя ждёт приятный сюрприз."_q,
	u"Лучшее решение уже рядом."_q, u"Не спеши — ответ придёт сам."_q,
	u"Скоро услышишь хорошую новость."_q, u"Смелый шаг окупится."_q,
};
inline const QStringList kTruths = {
	u"Какой навык ты хочешь освоить?"_q, u"Что тебя сейчас радует?"_q,
	u"Твой самый странный страх?"_q, u"О чём ты мечтал в детстве?"_q,
	u"Какую песню слушаешь чаще всего?"_q, u"Самый смешной случай за неделю?"_q,
};
inline const QStringList kDares = {
	u"Сделай комплимент собеседнику."_q, u"Напиши смешной факт о себе."_q,
	u"Отправь последнее фото из галереи."_q, u"Напиши сообщение только эмодзи."_q,
	u"Расскажи анекдот."_q, u"Поставь смешной статус на час."_q,
};
inline const QStringList kSlotIcons = { u"💎"_q, u"⭐️"_q, u"👑"_q, u"⚡"_q, u"❤️"_q };

inline QString MakePassword(int n) {
	const QString alpha = u"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!@#$%&*-_?"_q;
	for (;;) {
		QString pw;
		for (int i = 0; i < n; ++i) {
			pw += alpha[std::uniform_int_distribution<int>(0, alpha.size() - 1)(Rng())];
		}
		bool digit = false, upper = false, lower = false;
		for (const auto c : pw) {
			digit = digit || c.isDigit();
			upper = upper || c.isUpper();
			lower = lower || c.isLower();
		}
		if (digit && upper && lower) {
			return pw;
		}
	}
}

// RU <-> EN keyboard layout switch, like the old .sw command.
inline QString SwitchLayout(const QString &text) {
	static const QString ru = u"ёйцукенгшщзхъфывапролджэячсмитьбю.ЁЙЦУКЕНГШЩЗХЪФЫВАПРОЛДЖЭЯЧСМИТЬБЮ"_q;
	static const QString en = u"`qwertyuiop[]asdfghjkl;'zxcvbnm,./~QWERTYUIOP[]ASDFGHJKL;'ZXCVBNM,./"_q;
	bool cyrillic = false;
	for (const auto c : text) {
		cyrillic = cyrillic || (c.unicode() >= 0x0400 && c.unicode() <= 0x04FF);
	}
	const auto &from = cyrillic ? ru : en;
	const auto &to = cyrillic ? en : ru;
	auto result = text;
	for (auto &c : result) {
		const auto index = from.indexOf(c);
		if (index >= 0 && index < to.size()) {
			c = to[index];
		}
	}
	return result;
}

// Commands from the old bot that need network or Telegram API access.
// They are not ported yet: the client answers with a note instead of
// sending the command text into the chat.
inline bool IsPendingCommand(const QString &cmd) {
	static const QStringList pending = {
		u"weather"_q, u"w"_q, u"погода"_q, u"rate"_q, u"курс"_q, u"crypto"_q, u"c"_q,
		u"qr"_q, u"tr"_q, u"translate"_q, u"sum"_q, u"tldr"_q, u"remind"_q, u"r"_q,
		u"save"_q, u"s"_q, u"emojitest"_q, u"et"_q, u"afk"_q, u"e"_q, u"edit"_q,
		u"mute"_q, u"unmute"_q, u"del"_q, u"d"_q, u"antidel"_q, u"antidelete"_q,
		u"antiedit"_q, u"watch"_q, 		u"duel"_q, u"poll"_q, u"reaction"_q, u"react"_q,
		u"countdown"_q, u"cd"_q, u"clean"_q, u"randomuser"_q,
		u"quote"_q, u"q"_q, u"info"_q, u"admin"_q,
		u"stats"_q, u"ii"_q,
	};
	return pending.contains(cmd);
}

// ---- Interactive games: state lives in memory, answers are typed as commands.

struct QuizItem {
	QString question;
	QStringList options;
	int correct;
};

inline const QList<QuizItem> kQuiz = {
	{ u"Столица Австралии?"_q, { u"Сидней"_q, u"Канберра"_q, u"Мельбурн"_q }, 1 },
	{ u"Сколько планет в Солнечной системе?"_q, { u"8"_q, u"9"_q, u"7"_q }, 0 },
	{ u"Самый большой океан?"_q, { u"Атлантический"_q, u"Индийский"_q, u"Тихий"_q }, 2 },
	{ u"Кто написал «Войну и мир»?"_q, { u"Толстой"_q, u"Достоевский"_q, u"Чехов"_q }, 0 },
	{ u"Химический символ золота?"_q, { u"Ag"_q, u"Au"_q, u"Gd"_q }, 1 },
	{ u"Сколько секунд в часе?"_q, { u"3600"_q, u"6000"_q, u"360"_q }, 0 },
	{ u"Самая длинная река в мире?"_q, { u"Амазонка"_q, u"Волга"_q, u"Нил"_q }, 2 },
	{ u"Год первого полёта человека в космос?"_q, { u"1957"_q, u"1961"_q, u"1969"_q }, 1 },
	{ u"Какой газ мы выдыхаем?"_q, { u"Кислород"_q, u"Азот"_q, u"Углекислый"_q }, 2 },
	{ u"2 в 10-й степени?"_q, { u"1024"_q, u"512"_q, u"2048"_q }, 0 },
	{ u"Самое быстрое наземное животное?"_q, { u"Лев"_q, u"Гепард"_q, u"Антилопа"_q }, 1 },
	{ u"Столица Канады?"_q, { u"Торонто"_q, u"Оттава"_q, u"Монреаль"_q }, 1 },
};

struct GameState {
	int quizIndex = -1;          // active quiz question, -1 if none
	int guessSecret = -1;        // 1..5, -1 if none
	int hlNumber = -1;           // 1..100, -1 if none
	QString ttt;                 // 9 cells: '.', 'X' (you), 'O' (bot); empty if none
	QString wordchainLast;       // last word in the chain, empty if none
	QStringList wordchainUsed;
};

inline GameState &Games() {
	static GameState state;
	return state;
}

inline void StopGames() {
	Games() = GameState();
}

inline bool HasAnyGame() {
	const auto &g = Games();
	return g.quizIndex >= 0 || g.guessSecret >= 0 || g.hlNumber >= 0
		|| !g.ttt.isEmpty() || !g.wordchainLast.isEmpty();
}

inline QString GamesMenu() {
	return Header(u"🎮"_q, u"Игры"_q)
		+ u"  .quiz — викторина, ответ: .quiz 2\n"_q
		+ u"  .guess — угадай число 1–5, ответ: .guess 3\n"_q
		+ u"  .hl — выше или ниже 50, ответ: .hl выше\n"_q
		+ u"  .ttt — крестики-нолики, ход: .ttt 5\n"_q
		+ u"  .wordchain — цепочка слов, ход: .wordchain слово\n"_q
		+ u"  .stop — остановить текущую игру"_q;
}

// Next word must start with the last meaningful letter of the previous one.
inline QChar LastLetter(const QString &word) {
	for (int i = word.size() - 1; i >= 0; --i) {
		const auto c = word[i].toLower();
		if (c != u'ь' && c != u'ъ' && c != u'ы') {
			return c;
		}
	}
	return QChar();
}

inline const QStringList kChainWords = {
	u"арбуз"_q, u"банан"_q, u"виноград"_q, u"бублик"_q, u"дом"_q, u"ель"_q,
	u"жук"_q, u"зонт"_q, u"изба"_q, u"кошка"_q, u"лодка"_q, u"мяч"_q,
	u"нож"_q, u"окно"_q, u"пенал"_q, u"рыба"_q, u"сом"_q, u"тигр"_q,
	u"уголь"_q, u"фонарь"_q, u"хлеб"_q, u"царь"_q, u"чайка"_q, u"шапка"_q,
	u"щётка"_q, u"яблоко"_q, u"ёж"_q, u"мост"_q, u"осёл"_q, u"дерево"_q,
	u"тарелка"_q, u"облако"_q, u"книга"_q, u"гора"_q, u"ананас"_q,
};

inline QString TttBoard(const QString &board) {
	QString out;
	for (int row = 0; row < 3; ++row) {
		QStringList cells;
		for (int col = 0; col < 3; ++col) {
			const auto i = row * 3 + col;
			const auto c = board[i];
			cells << (c == u'.' ? QString::number(i + 1) : QString(c));
		}
		out += u"  "_q + cells.join(u"  |  "_q) + u"\n"_q;
	}
	return out;
}

inline char TttWinner(const QString &b) {
	static const int lines[8][3] = {
		{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6},
	};
	for (const auto &l : lines) {
		if (b[l[0]] != u'.' && b[l[0]] == b[l[1]] && b[l[1]] == b[l[2]]) {
			return b[l[0]].toLatin1();
		}
	}
	return b.contains(u'.') ? 0 : 'D';
}

// Bot move: win if possible, else block, else center, corners, sides.
inline int TttBotMove(const QString &b) {
	auto tryMark = [&](QChar mark) -> int {
		for (int i = 0; i < 9; ++i) {
			if (b[i] != u'.') continue;
			auto t = b;
			t[i] = mark;
			if (TttWinner(t) == mark.toLatin1()) return i;
		}
		return -1;
	};
	if (const auto win = tryMark(u'O'); win >= 0) return win;
	if (const auto block = tryMark(u'X'); block >= 0) return block;
	if (b[4] == u'.') return 4;
	for (const int corner : { 0, 2, 6, 8 }) {
		if (b[corner] == u'.') return corner;
	}
	for (int i = 0; i < 9; ++i) {
		if (b[i] == u'.') return i;
	}
	return -1;
}

// Handles game commands. Returns text or nullopt if cmd is not a game command.
inline std::optional<QString> RunGame(const QString &cmd, const QString &rest) {
	auto &g = Games();
	if (cmd == u"games"_q) {
		return GamesMenu();
	} else if (cmd == u"stop"_q) {
		const auto had = HasAnyGame();
		StopGames();
		return had ? QString(u"⏹ Игра остановлена."_q)
				   : QString(u"Сейчас нет активной игры."_q);
	} else if (cmd == u"quiz"_q) {
		if (g.quizIndex < 0 || rest.isEmpty()) {
			if (g.quizIndex < 0) {
				g.quizIndex = std::uniform_int_distribution<int>(0, kQuiz.size() - 1)(Rng());
			}
			const auto &q = kQuiz[g.quizIndex];
			QString text = Header(u"🧠"_q, u"Викторина"_q) + q.question + u"\n\n"_q;
			for (int i = 0; i < q.options.size(); ++i) {
				text += QString::number(i + 1) + u") "_q + q.options[i] + u"\n"_q;
			}
			return text + u"Ответ: .quiz 1, .quiz 2 или .quiz 3"_q;
		}
		bool ok = false;
		const auto answer = rest.toInt(&ok) - 1;
		const auto &q = kQuiz[g.quizIndex];
		if (!ok || answer < 0 || answer >= q.options.size()) {
			return u"❌ Ответь номером варианта: .quiz 1, .quiz 2 или .quiz 3"_q;
		}
		const auto right = answer == q.correct;
		const auto text = right
			? u"✅ Верно! "_q
			: u"❌ Неверно. Правильный ответ: "_q + q.options[q.correct] + u"\n"_q;
		g.quizIndex = -1;
		return Header(u"🧠"_q, u"Викторина"_q) + text;
	} else if (cmd == u"guess"_q) {
		if (g.guessSecret < 0) {
			g.guessSecret = std::uniform_int_distribution<int>(1, 5)(Rng());
			return Header(u"🎯"_q, u"Угадай число"_q)
				+ u"Я загадал число от 1 до 5.\nОтвет: .guess 3"_q;
		}
		bool ok = false;
		const auto answer = rest.toInt(&ok);
		if (!ok || answer < 1 || answer > 5) {
			return u"❌ Введи число от 1 до 5: .guess 3"_q;
		}
		const auto secret = g.guessSecret;
		g.guessSecret = -1;
		return Header(u"🎯"_q, u"Угадай число"_q)
			+ (answer == secret
				? u"🎉 Угадал!"_q
				: u"Не угадал. Было: "_q + QString::number(secret));
	} else if (cmd == u"hl"_q) {
		if (g.hlNumber < 0) {
			int n = 50;
			while (n == 50) {
				n = std::uniform_int_distribution<int>(1, 100)(Rng());
			}
			g.hlNumber = n;
			return Header(u"📈"_q, u"Выше или ниже"_q)
				+ u"Я загадал число от 1 до 100, оно не равно 50.\n"_q
				+ u"Больше 50 или меньше? Ответ: .hl выше или .hl ниже"_q;
		}
		const auto word = rest.toLower();
		const auto high = word == u"выше"_q || word == u"high"_q || word == u"больше"_q;
		const auto low = word == u"ниже"_q || word == u"low"_q || word == u"меньше"_q;
		if (!high && !low) {
			return u"❌ Ответь: .hl выше или .hl ниже"_q;
		}
		const auto n = g.hlNumber;
		const auto right = (high && n > 50) || (low && n < 50);
		g.hlNumber = -1;
		return Header(u"📈"_q, u"Выше или ниже"_q)
			+ u"Число было: "_q + QString::number(n) + u"\n"_q
			+ (right ? u"✅ Верно!"_q : u"❌ Неверно."_q);
	} else if (cmd == u"ttt"_q) {
		if (g.ttt.isEmpty()) {
			g.ttt = QString(9, u'.');
			return Header(u"❌⭕"_q, u"Крестики-нолики"_q)
				+ TttBoard(g.ttt)
				+ u"Ты — X. Ход: .ttt 1 … .ttt 9"_q;
		}
		bool ok = false;
		const auto cell = rest.toInt(&ok) - 1;
		if (!ok || cell < 0 || cell > 8) {
			return u"❌ Выбери клетку от 1 до 9: .ttt 5"_q;
		}
		if (g.ttt[cell] != u'.') {
			return u"❌ Клетка занята"_q;
		}
		g.ttt[cell] = u'X';
		auto result = TttWinner(g.ttt);
		if (!result) {
			const auto botCell = TttBotMove(g.ttt);
			if (botCell >= 0) {
				g.ttt[botCell] = u'O';
			}
			result = TttWinner(g.ttt);
		}
		QString text = Header(u"❌⭕"_q, u"Крестики-нолики"_q) + TttBoard(g.ttt);
		if (result == 'X') {
			text += u"🎉 Ты победил!"_q;
		} else if (result == 'O') {
			text += u"🤖 Победил бот."_q;
		} else if (result == 'D') {
			text += u"🤝 Ничья."_q;
		} else {
			text += u"Твой ход: .ttt 1 … .ttt 9"_q;
		}
		if (result) {
			g.ttt.clear();
		}
		return text;
	} else if (cmd == u"wordchain"_q) {
		if (g.wordchainLast.isEmpty()) {
			const auto start = kChainWords[std::uniform_int_distribution<int>(
				0,
				int(kChainWords.size()) - 1)(Rng())];
			g.wordchainLast = start;
			g.wordchainUsed = { start };
			return Header(u"💬"_q, u"Цепочка слов"_q)
				+ u"Первое слово: "_q + start + u"\n"_q
				+ u"Следующее — на букву «"_q + QString(LastLetter(start)) + u"»"_q;
		}
		const auto word = rest.toLower().trimmed();
		if (word.isEmpty()) {
			return u"❌ Напиши слово: .wordchain слово"_q;
		}
		const auto need = LastLetter(g.wordchainLast);
		if (word[0] != need) {
			return u"❌ Нужно слово на букву «"_q + QString(need) + u"»"_q;
		}
		if (g.wordchainUsed.contains(word)) {
			return u"❌ Это слово уже было"_q;
		}
		g.wordchainUsed << word;
		const auto botNeed = LastLetter(word);
		QStringList options;
		for (const auto &w : kChainWords) {
			if (w[0] == botNeed && !g.wordchainUsed.contains(w)) {
				options << w;
			}
		}
		if (options.isEmpty()) {
			StopGames();
			return Header(u"💬"_q, u"Цепочка слов"_q)
				+ u"🎉 Ты выиграл — у меня не осталось слов!"_q;
		}
		const auto botWord = Pick(options);
		g.wordchainUsed << botWord;
		g.wordchainLast = botWord;
		return Header(u"💬"_q, u"Цепочка слов"_q)
			+ u"Ты: "_q + word + u"\nБот: "_q + botWord + u"\n"_q
			+ u"Следующее — на букву «"_q + QString(LastLetter(botWord)) + u"»"_q;
	}
	return std::nullopt;
}

// ---- Spam commands. They send messages, so Run() only parses them and
// the chat widget does the actual sending (see PlanSpam).

struct SpamPlan {
	QString text;   // text of one message
	int count = 0;  // how many messages to send
	int delayMs = 0;
	bool numbered = false; // .dspam adds " (i/count)"
};

// .cspam текст        -> 20 messages, 0.1 s apart (as in the old bot)
// .dspam задержка кол-во текст -> up to 50 messages, delay up to 10 s
inline std::optional<SpamPlan> PlanSpam(const QString &text) {
	QString cmd;
	QString rest;
	if (!SplitCommand(text, &cmd, &rest)) {
		return std::nullopt;
	}
	if (cmd == u"cspam"_q) {
		if (rest.isEmpty()) {
			return std::nullopt;
		}
		return SpamPlan{ rest, 20, 100, false };
	}
	if (cmd == u"dspam"_q) {
		const auto args = rest.split(u' ', Qt::SkipEmptyParts);
		if (args.size() < 3) {
			return std::nullopt;
		}
		bool okDelay = false;
		bool okCount = false;
		const auto delay = std::min(
			QString(args[0]).replace(u',', u'.').toDouble(&okDelay),
			10.0);
		const auto count = args[1].toInt(&okCount);
		if (!okDelay || !okCount || delay < 0 || count < 1) {
			return std::nullopt;
		}
		// Text is everything after the first two arguments.
		const auto body = rest.section(u' ', 2).trimmed();
		if (body.isEmpty()) {
			return std::nullopt;
		}
		return SpamPlan{
			body,
			std::min(count, 50),
			int(delay * 1000),
			true,
		};
	}
	return std::nullopt;
}

inline QString SpamText(const SpamPlan &plan, int index) {
	return plan.numbered
		? plan.text + u" ("_q + QString::number(index + 1) + u"/"_q
			+ QString::number(plan.count) + u")"_q
		: plan.text;
}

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
		+ u"  .words текст — количество слов и символов\n"_q
		+ u"  .sw текст — переключить раскладку RU/EN\n\n"_q
		+ u"🎮 Игры\n"_q
		+ u"  .pass [длина] — случайный пароль\n"_q
		+ u"  .8ball вопрос — шар судьбы\n"_q
		+ u"  .rps камень|ножницы|бумага — камень, ножницы, бумага\n"_q
		+ u"  .slots — слоты\n"_q
		+ u"  .truth — правда или действие\n"_q
		+ u"  .fortune — предсказание"_q;
}

} // namespace details

using details::PlanSpam;
using details::SpamPlan;
using details::SpamText;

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

	// Aliases from the old bot.
	static const QHash<QString, QString> aliases = {
		{ u"h"_q, u"help"_q }, { u"menu"_q, u"help"_q }, { u"start"_q, u"help"_q },
		{ u"helpme"_q, u"help"_q }, { u"now"_q, u"time"_q }, { u"dice"_q, u"roll"_q },
		{ u"p"_q, u"percent"_q }, { u"conv"_q, u"convert"_q }, { u"rev"_q, u"reverse"_q },
		{ u"wc"_q, u"words"_q }, { u"password"_q, u"pass"_q }, { u"sw"_q, u"switch"_q },
		{ u"fortune"_q, u"fortune"_q },
	};
	if (const auto it = aliases.constFind(cmd); it != aliases.constEnd()) {
		cmd = it.value();
	}

	if (cmd == u"pass"_q) {
		bool ok = false;
		int n = rest.isEmpty() ? 16 : rest.toInt(&ok);
		if (!rest.isEmpty() && !ok) {
			n = 16;
		}
		n = std::clamp(n, 6, 64);
		return Header(u"🔒"_q, u"Пароль ("_q + QString::number(n) + u")"_q)
			+ MakePassword(n);
	} else if (cmd == u"8ball"_q) {
		return Header(u"🪐"_q, u"Шар судьбы"_q)
			+ (rest.isEmpty() ? QString() : u"Вопрос: "_q + rest + u"\n\n"_q)
			+ Pick(kBallAnswers);
	} else if (cmd == u"fortune"_q) {
		return Header(u"✨"_q, u"Предсказание"_q) + Pick(kFortunes);
	} else if (cmd == u"truth"_q) {
		const auto truth = std::uniform_int_distribution<int>(0, 1)(Rng()) == 0;
		return Header(u"🎭"_q, u"Правда или действие"_q)
			+ (truth ? u"Правда: "_q + Pick(kTruths)
					 : u"Действие: "_q + Pick(kDares));
	} else if (cmd == u"slots"_q) {
		QStringList reels;
		for (int i = 0; i < 3; ++i) {
			reels << Pick(kSlotIcons);
		}
		const auto unique = QSet<QString>(reels.begin(), reels.end()).size();
		const auto result = (unique == 1)
			? u"🎉 Джекпот!"_q
			: (unique == 2 ? u"✅ Почти! Два из трёх"_q : u"Не повезло"_q);
		return Header(u"🎰"_q, u"Слоты"_q)
			+ reels.join(u"  "_q) + u"\n\n"_q + result;
	} else if (cmd == u"rps"_q) {
		const auto arg = rest.toLower();
		struct Move { QString name; QString icon; QString beats; };
		const QHash<QString, Move> moves = {
			{ u"rock"_q, { u"Камень"_q, u"✊"_q, u"scissors"_q } },
			{ u"scissors"_q, { u"Ножницы"_q, u"✂️"_q, u"paper"_q } },
			{ u"paper"_q, { u"Бумага"_q, u"📄"_q, u"rock"_q } },
		};
		static const QHash<QString, QString> words = {
			{ u"камень"_q, u"rock"_q }, { u"ножницы"_q, u"scissors"_q },
			{ u"бумага"_q, u"paper"_q }, { u"rock"_q, u"rock"_q },
			{ u"scissors"_q, u"scissors"_q }, { u"paper"_q, u"paper"_q },
		};
		const auto key = words.value(arg);
		if (key.isEmpty()) {
			return Usage(u".rps камень|ножницы|бумага"_q);
		}
		const auto botKey = moves.keys()[std::uniform_int_distribution<int>(
			0,
			int(moves.size()) - 1)(Rng())];
		const auto &me = moves[key];
		const auto &bot = moves[botKey];
		const auto result = (key == botKey)
			? u"Ничья"_q
			: (me.beats == botKey ? u"Победа"_q : u"Проигрыш"_q);
		return Header(u"🎮"_q, u"Камень, ножницы, бумага"_q)
			+ u"Ты: "_q + me.icon + u" "_q + me.name + u"\n"_q
			+ u"Бот: "_q + bot.icon + u" "_q + bot.name + u"\n\n"_q
			+ result;
	} else if (cmd == u"switch"_q) {
		if (rest.isEmpty()) {
			return Usage(u".sw текст — переключает раскладку RU/EN"_q);
		}
		return Header(u"⌨️"_q, u"Раскладка"_q) + SwitchLayout(rest);
	} else if (cmd == u"cspam"_q) {
		return Usage(u".cspam текст — 20 сообщений подряд"_q);
	} else if (cmd == u"dspam"_q) {
		return Usage(u".dspam задержка_сек количество текст — например .dspam 1 5 привет"_q);
	} else if (cmd == u"bom"_q) {
		return Header(u"🚫"_q, u"Команда не добавлена"_q)
			+ u"Отслеживание того, когда конкретный человек был в сети, "_q
			+ u"без его ведома не делается."_q;
	} else if (const auto game = RunGame(cmd, rest)) {
		return game;
	} else if (IsPendingCommand(cmd)) {
		return Header(u"🚧"_q, u"Команда ещё не перенесена"_q)
			+ u"«."_q + cmd + u"» будет добавлена в следующем обновлении мода."_q;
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
