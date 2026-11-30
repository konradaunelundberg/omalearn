#include "check.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>

namespace omalearn::detail {

namespace {

std::u32string decode(std::string_view s)
{
    std::u32string out;
    for (size_t i = 0; i < s.size();) {
        const auto c = std::uint8_t(s[i]);
        int n = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        char32_t cp = n == 0 ? c : n == 1 ? (c & 0x1F) : n == 2 ? (c & 0x0F) : (c & 0x07);
        ++i;
        for (; n > 0 && i < s.size(); --n, ++i)
            cp = (cp << 6) | (std::uint8_t(s[i]) & 0x3F);
        out += cp;
    }
    return out;
}

std::string encode(const std::u32string &s)
{
    std::string out;
    for (char32_t cp : s) {
        if (cp < 0x80) {
            out += char(cp);
        } else if (cp < 0x800) {
            out += char(0xC0 | (cp >> 6));
            out += char(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            out += char(0xE0 | (cp >> 12));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        } else {
            out += char(0xF0 | (cp >> 18));
            out += char(0x80 | ((cp >> 12) & 0x3F));
            out += char(0x80 | ((cp >> 6) & 0x3F));
            out += char(0x80 | (cp & 0x3F));
        }
    }
    return out;
}

char32_t lower(char32_t c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xC0 && c <= 0xDE && c != 0xD7) || (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) ||
        (c >= 0x410 && c <= 0x42F))
        return c + 0x20;
    if (c >= 0x400 && c <= 0x40F)
        return c + 0x50;
    if (c == 0x178)
        return 0xFF;
    const bool evenUpper = (c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177);
    const bool oddUpper = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E);
    if ((evenUpper && c % 2 == 0) || (oddUpper && c % 2 == 1))
        return c + 1;
    return c;
}

/** The letter without its accent, for the Latin letters that have one; '.' keeps the letter. */
constexpr std::string_view LATIN1 = "AAAAAA.CEEEEIIIIDNOOOOO.OUUUUY..aaaaaa.ceeeeiiii.nooooo.ouuuuy.y";
constexpr std::string_view LATIN_A = "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIi..JjKk.LlLlLlLlLlNnNnNn...OoOoOo.."
                                     "RrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZz.";
static_assert(LATIN1.size() == 64 && LATIN_A.size() == 128);

char32_t base(char32_t c)
{
    char b = '.';
    if (c >= 0xC0 && c <= 0xFF)
        b = LATIN1[c - 0xC0];
    else if (c >= 0x100 && c <= 0x17F)
        b = LATIN_A[c - 0x100];
    return b == '.' ? c : char32_t(b);
}

bool isSpace(char32_t c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == 0xA0 || c == 0x202F || c == 0x2009; }

bool isPunctuation(char32_t c)
{
    if (c < 0x80)
        return (c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~');
    return c == 0xA1 || c == 0xAB || c == 0xBB || c == 0xBF || c == 0xB7 || (c >= 0x2010 && c <= 0x2027) ||
           (c >= 0x2039 && c <= 0x203A);
}

std::string normalised(std::string_view text, bool caseSensitive, const std::set<std::string> &rules)
{
    std::u32string s;
    for (char32_t c : decode(text)) {
        if (rules.count("diacritics") && c >= 0x300 && c <= 0x36F)
            continue;
        if (rules.count("punctuation") && isPunctuation(c))
            continue;
        if (rules.count("diacritics"))
            c = base(c);
        if (!caseSensitive)
            c = lower(c);
        s += c;
    }
    if (rules.count("whitespace")) {
        std::u32string out;
        for (char32_t c : s) {
            if (isSpace(c)) {
                if (!out.empty() && out.back() != ' ')
                    out += ' ';
            } else {
                out += c;
            }
        }
        if (!out.empty() && out.back() == ' ')
            out.pop_back();
        s = out;
    }
    return encode(s);
}

std::string trim(std::string_view s)
{
    std::u32string u = decode(s);
    size_t a = 0, b = u.size();
    while (a < b && isSpace(u[a]))
        ++a;
    while (b > a && isSpace(u[b - 1]))
        --b;
    return encode(u.substr(a, b - a));
}

/** A decimal in the course's notation: digits with one decimal mark, optional sign; spaces group thousands. */
std::optional<double> decimal(std::string_view text, bool comma, std::string &issue)
{
    std::string s;
    for (char32_t c : decode(text)) {
        if (isSpace(c))
            continue;
        if (c == 0x2212)
            c = '-';
        if (c >= 0x80) {
            issue = "not a number";
            return std::nullopt;
        }
        s += char(c);
    }
    const char mark = comma ? ',' : '.';
    const char other = comma ? '.' : ',';
    if (s.find(other) != std::string::npos) {
        issue = comma ? "write decimals with a comma, like 3,5" : "write decimals with a point, like 3.5";
        return std::nullopt;
    }
    size_t i = s.empty() || (s[0] != '-' && s[0] != '+') ? 0 : 1;
    int digits = 0, marks = 0;
    for (size_t j = i; j < s.size(); ++j) {
        if (s[j] >= '0' && s[j] <= '9')
            ++digits;
        else if (s[j] == mark)
            ++marks;
        else
            digits = -1000;
    }
    if (digits <= 0 || marks > 1) {
        issue = "not a number";
        return std::nullopt;
    }
    std::replace(s.begin(), s.end(), mark, '.');
    if (s[0] == '+')
        s.erase(0, 1);
    double v = 0;
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (r.ec != std::errc() || r.ptr != s.data() + s.size()) {
        issue = "not a number";
        return std::nullopt;
    }
    return v;
}

/** A number as typed: a decimal or a fraction `a/b`, optionally followed by the item's unit. */
std::optional<double> number(std::string text, const json &item, bool comma, std::string &issue)
{
    text = trim(text);
    const std::string unit = item.value("unit", "");
    if (!unit.empty() && text.size() >= unit.size() && text.compare(text.size() - unit.size(), unit.size(), unit) == 0)
        text = trim(text.substr(0, text.size() - unit.size()));
    if (text.empty()) {
        issue = "type a number";
        return std::nullopt;
    }
    if (const size_t slash = text.find('/'); slash != std::string::npos) {
        const auto a = decimal(text.substr(0, slash), comma, issue);
        const auto b = a ? decimal(text.substr(slash + 1), comma, issue) : std::nullopt;
        if (!b)
            return std::nullopt;
        if (*b == 0) {
            issue = "cannot divide by zero";
            return std::nullopt;
        }
        return *a / *b;
    }
    return decimal(text, comma, issue);
}

bool near(double x, const json &item, double target)
{
    double allowed = item.contains("relTolerance") ? item["relTolerance"].get<double>() * std::abs(target)
                                                   : item.value("tolerance", 0.0);
    // Room for the rounding of decimal fractions in binary, never for a real difference.
    allowed += 1e-9 * std::max(1.0, std::abs(target));
    return std::abs(x - target) <= allowed;
}

std::vector<int> chosen(const json &v)
{
    std::vector<int> out;
    if (v.is_array())
        for (const json &x : v)
            out.push_back(x.get<int>());
    else
        out.push_back(v.get<int>());
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

std::string numberText(double v, bool comma)
{
    char buffer[64];
    const auto r = std::to_chars(buffer, buffer + sizeof buffer, v);
    std::string s(buffer, r.ptr);
    if (comma)
        std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

} // namespace

bool decimalComma(const std::string &language)
{
    static const std::set<std::string> comma = {"af", "az", "be", "bg", "bs", "ca", "cs", "da", "de", "el", "es", "et",
                                                "eu", "fi", "fo", "fr", "gl", "hr", "hu", "hy", "id", "is", "it", "ka",
                                                "kk", "ky", "lt", "lv", "mk", "mn", "nb", "nl", "nn", "no", "pl", "pt",
                                                "ro", "ru", "sk", "sl", "sq", "sr", "sv", "tr", "uk", "uz", "vi"};
    static const std::set<std::string> point = {"es-MX", "es-US", "es-PR", "de-CH", "it-CH", "de-LI"};
    if (point.count(language))
        return false;
    return comma.count(language.substr(0, language.find('-')));
}

double guessChance(const json &item)
{
    if (item.value("kind", "") != "choice")
        return 0;
    const double n = double(item["options"].size());
    // Several correct: the learner is told so, and a guess is any set of two or more options.
    if (item["correct"].is_array() && item["correct"].size() > 1)
        return 1.0 / std::max(1.0, std::pow(2.0, n) - n - 1);
    return 1.0 / std::max(1.0, n);
}

Checked checkAnswer(const json &item, const json &answer, const std::vector<int> &order, bool comma)
{
    Checked out;
    const std::string kind = item.value("kind", "");
    const json &misconceptions = item.value("misconceptions", json::array());
    auto unreadable = [&](const std::string &issue) {
        out.readable = false;
        out.issue = issue;
        return out;
    };
    if (kind == "choice") {
        const json &options = item["options"];
        std::vector<int> picked;
        auto index = [&](const json &x) { return x.is_number_integer() && x.get<int>() >= 0 && x.get<int>() < int(options.size()); };
        const bool ok = answer.is_array() ? !answer.empty() && std::all_of(answer.begin(), answer.end(), index) : index(answer);
        if (!ok)
            return unreadable("choose an option");
        for (int shown : chosen(answer))
            picked.push_back(order.empty() ? shown : order[size_t(shown)]);
        std::sort(picked.begin(), picked.end());
        for (int p : picked)
            out.response += (out.response.empty() ? "" : "; ") + options[size_t(p)].get<std::string>();
        out.correct = picked == chosen(item["correct"]);
        for (const json &m : misconceptions)
            if (!out.correct && chosen(m["match"]) == picked)
                out.misconception = m["feedback"];
        return out;
    }
    if (!answer.is_string() && !(kind == "number" && answer.is_number()))
        return unreadable("type an answer");
    if (kind == "text") {
        const std::string typed = answer;
        out.response = trim(typed);
        if (out.response.empty())
            return unreadable("type an answer");
        const bool caseSensitive = item.value("caseSensitive", false);
        const auto rules = item.value("normalize", std::set<std::string>{"whitespace"});
        const std::string mine = normalised(typed, caseSensitive, rules);
        for (const json &a : item["accept"])
            out.correct = out.correct || normalised(a.get<std::string>(), caseSensitive, rules) == mine;
        for (const json &m : misconceptions)
            if (!out.correct && normalised(m["match"].get<std::string>(), caseSensitive, rules) == mine)
                out.misconception = m["feedback"];
        return out;
    }
    if (kind == "number") {
        std::string issue;
        const std::optional<double> x = answer.is_number() ? std::optional<double>(answer.get<double>())
                                                           : number(answer.get<std::string>(), item, comma, issue);
        if (!x)
            return unreadable(issue);
        out.response = answer.is_number() ? numberText(*x, comma) : trim(answer.get<std::string>());
        out.correct = near(*x, item, item["value"].get<double>());
        for (const json &m : misconceptions)
            if (!out.correct && near(*x, item, m["match"].get<double>()))
                out.misconception = m["feedback"];
        return out;
    }
    return unreadable("this item is not checked by rule");
}

std::string expectedText(const json &item, bool comma)
{
    const std::string kind = item.value("kind", "");
    if (kind == "choice") {
        std::string out;
        for (int i : chosen(item["correct"]))
            out += (out.empty() ? "" : "; ") + item["options"][size_t(i)].get<std::string>();
        return out;
    }
    if (kind == "text")
        return item["accept"][0];
    if (kind == "number") {
        const std::string unit = item.value("unit", "");
        return numberText(item["value"].get<double>(), comma) + (unit.empty() ? "" : " " + unit);
    }
    return item.value("answer", "");
}

} // namespace omalearn::detail
